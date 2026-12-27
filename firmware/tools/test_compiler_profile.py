#!/usr/bin/env python3
"""Configure real CMake targets; prove private flags and fail-closed SDK guards."""
import json
from pathlib import Path
import re
import shlex
import subprocess
import tempfile
import unittest

from check_compiler_profile import audit

HELPER = Path(__file__).resolve().parents[1] / "cmake/firmware_optimization.cmake"


class CompilerProfile(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="sbb-compiler-")
        self.base = Path(self.temp.name)
        self.src, self.build = self.base / "project", self.base / "build"
        self.src.mkdir()
        for path in (
            "project/app/owned",
            "project/lib/header",
            "project/managed_components/extra",
            "components/sdk",
        ):
            (self.base / path).mkdir(parents=True, exist_ok=True)
        for path in (
            "project/app/owned/owned.c",
            "components/sdk/sdk.c",
            "project/managed_components/extra/managed.c",
        ):
            (self.base / path).write_text("int fixture(void) { return 1; }\n")
        cmake = r"""
cmake_minimum_required(VERSION 3.16)
project(profile_fixture C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
file(WRITE "${CMAKE_BINARY_DIR}/project_description.json" "{\"idf_path\":\"${CMAKE_SOURCE_DIR}/..\",\"project_version\":\"fixture\"}\n")
add_compile_options(-Og)
add_library(owned_lib STATIC app/owned/owned.c)
add_library(sdk_lib STATIC ../components/sdk/sdk.c)
add_library(header_lib INTERFACE)
add_library(managed_lib STATIC managed_components/extra/managed.c)
target_link_libraries(sdk_lib PRIVATE owned_lib header_lib)
function(idf_build_get_property output property)
  if(property STREQUAL "IDF_PATH")
    set(${output} "${CMAKE_SOURCE_DIR}/.." PARENT_SCOPE)
    return()
  endif()
  if(NOT property STREQUAL "BUILD_COMPONENTS")
    message(FATAL_ERROR "Unexpected build-property access")
  endif()
  set(${output} "owned;sdk;header;managed" PARENT_SCOPE)
endfunction()
function(idf_component_get_property output component property)
  if(property STREQUAL "COMPONENT_LIB")
    set(${output} "${component}_lib" PARENT_SCOPE)
  elseif(property STREQUAL "COMPONENT_DIR")
    if(component STREQUAL "owned")
      set(path "${CMAKE_SOURCE_DIR}/app/owned")
    elseif(component STREQUAL "sdk")
      set(path "${CMAKE_SOURCE_DIR}/../components/sdk")
    elseif(component STREQUAL "header")
      set(path "${CMAKE_SOURCE_DIR}/lib/header")
    else()
      set(path "${CMAKE_SOURCE_DIR}/managed_components/extra")
    endif()
    set(${output} "${path}" PARENT_SCOPE)
  else()
    message(FATAL_ERROR "Unexpected component-property access")
  endif()
endfunction()
foreach(setting COMPILER_OPTIMIZATION_DEBUG FREERTOS_TASK_FUNCTION_WRAPPER COMPILER_OPTIMIZATION_ASSERTIONS_ENABLE)
  if(NOT DEFINED CONFIG_${setting})
    set(CONFIG_${setting} y)
  endif()
endforeach()
if(NOT DEFINED CONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL)
  set(CONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL 2)
endif()
include(@HELPER@)
sbb_apply_firmware_optimization()
"""
        self.src.joinpath("CMakeLists.txt").write_text(
            cmake.replace("@HELPER@", '"' + HELPER.as_posix() + '"')
        )

    def tearDown(self):
        self.temp.cleanup()

    def configure(self, mode, *settings):
        return subprocess.run(
            [
                "cmake",
                "-S",
                str(self.src),
                "-B",
                str(self.build),
                "-G",
                "Ninja",
                "-DSBB_FIRMWARE_OPTIMIZATION=" + mode,
                *settings,
            ],
            text=True,
            capture_output=True,
        )

    def check_mode(self, mode, expected):
        p = self.configure(mode)
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        profile = json.loads((self.build / "sbb-compiler-profile.json").read_text())
        self.assertEqual([x["component"] for x in profile["components"]], ["owned"])
        self.assertEqual(profile["sdk_optimization"], "debug")
        self.assertTrue(profile["sdk_task_wrapper"])
        self.build.joinpath("sdkconfig").write_text(
            "CONFIG_COMPILER_OPTIMIZATION_DEBUG=y\nCONFIG_FREERTOS_TASK_FUNCTION_WRAPPER=y\nCONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_ENABLE=y\nCONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL=2\n"
        )
        checked = audit(self.build)
        self.assertEqual(checked["project_translation_units"], 1)
        self.assertEqual(checked["sdk_translation_units"], 2)
        self.assertFalse(checked["wrapper_symbol_verified"])
        options = {}
        for entry in json.loads((self.build / "compile_commands.json").read_text()):
            flags = [x for x in shlex.split(entry["command"]) if re.fullmatch(r"-O[0-3gsz]", x)]
            options[Path(entry["file"]).name] = flags
        self.assertEqual(options["owned.c"][-1], expected)
        self.assertEqual(options["sdk.c"], ["-Og"])
        self.assertEqual(options["managed.c"], ["-Og"])
        if expected != "-Og":
            self.assertEqual(options["owned.c"], ["-Og", expected])

    def test_performance_private_to_project(self):
        self.check_mode("performance", "-O2")

    def test_size_private_to_project(self):
        self.check_mode("size", "-Os")

    def test_default_preserves_sdk_flags(self):
        self.check_mode("sdk-default", "-Og")

    def damage_command(self, name, suffix):
        p = self.build / "compile_commands.json"
        entries = json.loads(p.read_text())
        entry = next(x for x in entries if Path(x["file"]).name == name)
        entry["command"] += suffix
        p.write_text(json.dumps(entries))

    def test_sdk_flag_leak_is_detected(self):
        self.check_mode("performance", "-O2")
        self.damage_command("sdk.c", " -O2")
        with self.assertRaisesRegex(ValueError, "SDK.*optimization"):
            audit(self.build)

    def test_ineffective_project_override_is_detected(self):
        self.check_mode("performance", "-O2")
        self.damage_command("owned.c", " -Og")
        with self.assertRaisesRegex(ValueError, "Project optimization is not effective"):
            audit(self.build)

    def test_compiler_assertion_suppression_is_detected(self):
        self.check_mode("size", "-Os")
        self.damage_command("owned.c", " -DNDEBUG")
        with self.assertRaisesRegex(ValueError, "Forbidden assertion"):
            audit(self.build)

    def test_other_sdk_configuration_change_is_detected(self):
        self.check_mode("size", "-Os")
        baseline = self.base / "baseline"
        baseline.mkdir()
        original = (self.build / "sdkconfig").read_text()
        (baseline / "sdkconfig").write_text(original)
        (self.build / "sdkconfig").write_text(original + "CONFIG_NEW_FEATURE=y\n")
        with self.assertRaisesRegex(ValueError, "SDK configuration changed"):
            audit(self.build, baseline)

    def test_external_component_cannot_be_claimed_as_project(self):
        self.check_mode("performance", "-O2")
        p = self.build / "sbb-compiler-profile.json"
        manifest = json.loads(p.read_text())
        manifest["components"].append({"component": "sdk", "target": "sdk_lib", "path": "../sdk"})
        p.write_text(json.dumps(manifest))
        with self.assertRaisesRegex(ValueError, "Invalid project component path"):
            audit(self.build)

    def test_external_source_cannot_be_disguised_by_manifest(self):
        self.check_mode("performance", "-O2")
        p = self.build / "sbb-compiler-profile.json"
        manifest = json.loads(p.read_text())
        manifest["components"].append(
            {"component": "sdk", "target": "sdk_lib", "path": "app/disguised"}
        )
        p.write_text(json.dumps(manifest))
        self.damage_command("sdk.c", " -O2")
        with self.assertRaisesRegex(ValueError, "scope includes an external source"):
            audit(self.build)

    def add_empty_anchor(self):
        self.check_mode("size", "-Os")
        source = self.build / "project_elf_src_esp32s3.c"
        source.write_bytes(b"")
        path = self.build / "compile_commands.json"
        entries = json.loads(path.read_text())
        sdk = next(x for x in entries if Path(x["file"]).name == "sdk.c")
        arguments = shlex.split(sdk["command"])
        arguments = [x for x in arguments if x != "-Og"]
        arguments[arguments.index("-o") + 1] = (
            "CMakeFiles/backbone.elf.dir/project_elf_src_esp32s3.c.obj"
        )
        arguments[-1] = str(source)
        entries.append({"file": str(source), "directory": str(self.build), "arguments": arguments})
        path.write_text(json.dumps(entries))
        baseline = self.base / "baseline"
        baseline.mkdir()
        for name in ("sdkconfig", "CMakeCache.txt", "compile_commands.json"):
            (baseline / name).write_text(
                (self.build / name).read_text().replace(str(self.build), str(baseline))
            )
        (baseline / source.name).write_bytes(b"")
        return baseline

    def test_exact_empty_sdk_anchor_preserves_baseline(self):
        baseline = self.add_empty_anchor()
        result = audit(self.build, baseline)
        self.assertEqual(result["empty_sdk_elf_anchors_identical_to_baseline"], 1)

    def test_empty_anchor_requires_baseline(self):
        self.add_empty_anchor()
        with self.assertRaisesRegex(ValueError, "SDK.*optimization"):
            audit(self.build)

    def test_anchor_must_remain_empty(self):
        baseline = self.add_empty_anchor()
        (self.build / "project_elf_src_esp32s3.c").write_text("int injected;")
        with self.assertRaisesRegex(ValueError, "SDK.*optimization"):
            audit(self.build, baseline)

    def test_anchor_flag_difference_is_rejected(self):
        baseline = self.add_empty_anchor()
        path = self.build / "compile_commands.json"
        entries = json.loads(path.read_text())
        entries[-1]["arguments"].append("-fno-stack-protector")
        path.write_text(json.dumps(entries))
        with self.assertRaisesRegex(ValueError, "SDK.*optimization"):
            audit(self.build, baseline)

    def test_response_file_flag_leak_is_detected(self):
        self.check_mode("size", "-Os")
        response = self.build / "injected.rsp"
        response.write_text("-O2")
        self.damage_command("sdk.c", ' @"' + str(response) + '"')
        with self.assertRaisesRegex(ValueError, "SDK.*optimization"):
            audit(self.build)

    def test_cyclic_response_file_is_rejected(self):
        self.check_mode("size", "-Os")
        response = self.build / "cyclic.rsp"
        response.write_text('@"' + str(response) + '"')
        self.damage_command("sdk.c", ' @"' + str(response) + '"')
        with self.assertRaisesRegex(ValueError, "Cyclic compiler response"):
            audit(self.build)

    def sdk_trial(self):
        self.check_mode("size", "-Os")
        baseline = self.base / "sdk-baseline"
        baseline.mkdir()
        for name in (
            "sdkconfig",
            "CMakeCache.txt",
            "compile_commands.json",
            "project_description.json",
        ):
            (baseline / name).write_text(
                (self.build / name).read_text().replace(str(self.build), str(baseline))
            )
        p = self.configure("size-with-sdk")
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        return baseline

    def test_sdk_size_preserves_guards_and_private_scope(self):
        baseline = self.sdk_trial()
        result = audit(self.build, baseline)
        self.assertEqual(result["sdk_optimization"], "-Os")
        self.assertEqual(result["sdk_c_cpp_units_optimized"], 1)
        self.assertTrue(result["non_optimization_flags_match_baseline"])
        entries = json.loads((self.build / "compile_commands.json").read_text())
        actual = {
            Path(x["file"]).name: [
                a for a in shlex.split(x["command"]) if re.fullmatch(r"-O[0-3gsz]", a)
            ]
            for x in entries
        }
        self.assertEqual(
            actual, {"owned.c": ["-Og", "-Os"], "sdk.c": ["-Og", "-Os"], "managed.c": ["-Og"]}
        )

    def test_sdk_size_requires_baseline(self):
        self.sdk_trial()
        with self.assertRaisesRegex(ValueError, "baseline command proof"):
            audit(self.build)

    def test_sdk_size_non_optimization_change_is_rejected(self):
        baseline = self.sdk_trial()
        self.damage_command("sdk.c", " -fno-stack-protector")
        with self.assertRaisesRegex(ValueError, "Non-optimization compiler flags changed"):
            audit(self.build, baseline)

    def test_sdk_size_project_non_optimization_change_is_rejected(self):
        baseline = self.sdk_trial()
        self.damage_command("owned.c", " -fno-stack-protector")
        with self.assertRaisesRegex(ValueError, "Non-optimization compiler flags changed"):
            audit(self.build, baseline)

    def test_sdk_root_forgery_is_rejected(self):
        baseline = self.sdk_trial()
        path = self.build / "sbb-compiler-profile.json"
        manifest = json.loads(path.read_text())
        manifest["sdk_root"] = str(self.src)
        path.write_text(json.dumps(manifest))
        with self.assertRaisesRegex(ValueError, "SDK component root differs"):
            audit(self.build, baseline)

    def test_sdk_size_effective_override_required(self):
        baseline = self.sdk_trial()
        self.damage_command("sdk.c", " -Og")
        with self.assertRaisesRegex(ValueError, "SDK component optimization is not effective"):
            audit(self.build, baseline)

    def test_sdk_size_must_not_optimize_managed_components(self):
        baseline = self.sdk_trial()
        self.damage_command("managed.c", " -Os")
        with self.assertRaisesRegex(ValueError, "SDK.*optimization"):
            audit(self.build, baseline)

    def test_sdk_size_no_lost_compiler_unit(self):
        baseline = self.sdk_trial()
        path = self.build / "compile_commands.json"
        entries = json.loads(path.read_text())
        entries = [x for x in entries if Path(x["file"]).name != "managed.c"]
        path.write_text(json.dumps(entries))
        with self.assertRaisesRegex(ValueError, "Compiler units disappeared"):
            audit(self.build, baseline)

    def test_sdk_assembly_retains_baseline_flags(self):
        path = self.src / "CMakeLists.txt"
        text = path.read_text().replace(
            "project(profile_fixture C)", "project(profile_fixture C ASM)"
        )
        text = text.replace(
            "add_library(sdk_lib STATIC ../components/sdk/sdk.c)",
            "add_library(sdk_lib STATIC ../components/sdk/sdk.c ../components/sdk/empty.S)",
        )
        path.write_text(text)
        (self.base / "components/sdk/empty.S").write_text("// Empty assembly fixture\n")
        # The generic old helper count includes non-project assembly.
        baseline = self.base / "assembly-baseline"
        baseline.mkdir()
        p = self.configure("size")
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        self.build.joinpath("sdkconfig").write_text(
            "CONFIG_COMPILER_OPTIMIZATION_DEBUG=y\nCONFIG_FREERTOS_TASK_FUNCTION_WRAPPER=y\nCONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_ENABLE=y\nCONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL=2\n"
        )
        for name in (
            "sdkconfig",
            "CMakeCache.txt",
            "compile_commands.json",
            "project_description.json",
        ):
            (baseline / name).write_text(
                (self.build / name).read_text().replace(str(self.build), str(baseline))
            )
        p = self.configure("size-with-sdk")
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        result = audit(self.build, baseline)
        self.assertEqual(result["sdk_c_cpp_units_optimized"], 1)
        command = next(
            x["command"]
            for x in json.loads((self.build / "compile_commands.json").read_text())
            if Path(x["file"]).suffix == ".S"
        )
        self.assertEqual(
            [a for a in shlex.split(command) if re.fullmatch(r"-O[0-3gsz]", a)], ["-Og"]
        )

    def test_sdk_cannot_claim_project_managed_source(self):
        baseline = self.sdk_trial()
        path = self.build / "sbb-compiler-profile.json"
        manifest = json.loads(path.read_text())
        manifest["sdk_components"].append(
            {"component": "managed", "target": "managed_lib", "path": "managed"}
        )
        path.write_text(json.dumps(manifest))
        with self.assertRaisesRegex(ValueError, "SDK optimization scope includes a non-SDK source"):
            audit(self.build, baseline)

    def test_sdk_flag_label_cannot_disagree_with_r2(self):
        self.check_mode("size", "-Os")
        path = self.build / "sbb-compiler-profile.json"
        manifest = json.loads(path.read_text())
        manifest["sdk_flag"] = "-Os"
        path.write_text(json.dumps(manifest))
        with self.assertRaisesRegex(ValueError, "SDK codegen flag differs"):
            audit(self.build)

    def test_sdk_component_path_escape_is_rejected(self):
        baseline = self.sdk_trial()
        path = self.build / "sbb-compiler-profile.json"
        manifest = json.loads(path.read_text())
        manifest["sdk_components"][0]["path"] = "../outside"
        path.write_text(json.dumps(manifest))
        with self.assertRaisesRegex(ValueError, "Invalid SDK component path"):
            audit(self.build, baseline)

    def version_metadata(self, baseline, wrong=False):
        for build, version in ((baseline, "0.6.0"), (self.build, "0.7.0")):
            path = build / "project_description.json"
            desc = json.loads(path.read_text())
            desc["project_version"] = version
            path.write_text(json.dumps(desc))
            path = build / "compile_commands.json"
            entries = json.loads(path.read_text())
            entry = next(x for x in entries if Path(x["file"]).name == "owned.c")
            fw = "9.9.9" if wrong and build == self.build else version
            entry["command"] += ' -DPROJECT_VER="' + version + '" -DFW_VERSION="' + fw + '"'
            path.write_text(json.dumps(entries))

    def test_only_expected_version_metadata_changes_are_allowed(self):
        baseline = self.sdk_trial()
        self.version_metadata(baseline)
        self.assertTrue(audit(self.build, baseline)["non_optimization_flags_match_baseline"])

    def test_version_define_must_match_build_identity(self):
        baseline = self.sdk_trial()
        self.version_metadata(baseline, wrong=True)
        with self.assertRaisesRegex(ValueError, "version define differs"):
            audit(self.build, baseline)

    def reject(self, mode, setting, diagnostic):
        p = self.configure(mode, setting)
        self.assertNotEqual(p.returncode, 0)
        self.assertIn(diagnostic, p.stdout + p.stderr)
        self.assertFalse((self.build / "sbb-compiler-profile.json").exists())

    def test_unknown_profile_rejected(self):
        self.reject(
            "turbo", "-DCONFIG_COMPILER_OPTIMIZATION_DEBUG=y", "Unknown SBB_FIRMWARE_OPTIMIZATION"
        )

    def test_sdk_release_feature_profile_rejected(self):
        self.reject("performance", "-DCONFIG_COMPILER_OPTIMIZATION_DEBUG=n", "require SDK Debug")

    def test_missing_task_wrapper_rejected(self):
        self.reject("performance", "-DCONFIG_FREERTOS_TASK_FUNCTION_WRAPPER=n", "require SDK Debug")

    def test_disabled_assertions_rejected(self):
        self.reject(
            "size",
            "-DCONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_ENABLE=n",
            "require enabled SDK assertions",
        )

    def test_changed_assertion_level_rejected(self):
        self.reject(
            "size",
            "-DCONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL=0",
            "require enabled SDK assertions",
        )


if __name__ == "__main__":
    unittest.main()
