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

HELPER = Path(__file__).resolve().parents[1] / 'cmake/firmware_optimization.cmake'

class CompilerProfile(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='sbb-compiler-')
        self.base = Path(self.temp.name)
        self.src, self.build = self.base/'project', self.base/'build'
        self.src.mkdir()
        for path in ('project/app/owned', 'project/lib/header',
                     'project/managed_components/extra', 'sdk'):
            (self.base/path).mkdir(parents=True, exist_ok=True)
        for path in ('project/app/owned/owned.c', 'sdk/sdk.c',
                     'project/managed_components/extra/managed.c'):
            (self.base/path).write_text('int fixture(void) { return 1; }\n')
        cmake = r'''
cmake_minimum_required(VERSION 3.16)
project(profile_fixture C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options(-Og)
add_library(owned_lib STATIC app/owned/owned.c)
add_library(sdk_lib STATIC ../sdk/sdk.c)
add_library(header_lib INTERFACE)
add_library(managed_lib STATIC managed_components/extra/managed.c)
target_link_libraries(sdk_lib PRIVATE owned_lib header_lib)
function(idf_build_get_property output property)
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
      set(path "${CMAKE_SOURCE_DIR}/../sdk")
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
'''
        self.src.joinpath('CMakeLists.txt').write_text(
            cmake.replace('@HELPER@', '"'+HELPER.as_posix()+'"'))

    def tearDown(self):
        self.temp.cleanup()

    def configure(self, mode, *settings):
        return subprocess.run(['cmake', '-S', str(self.src), '-B', str(self.build),
                               '-G', 'Ninja', '-DSBB_FIRMWARE_OPTIMIZATION='+mode,
                               *settings], text=True, capture_output=True)

    def check_mode(self, mode, expected):
        p = self.configure(mode)
        self.assertEqual(p.returncode, 0, p.stdout+p.stderr)
        profile = json.loads((self.build/'sbb-compiler-profile.json').read_text())
        self.assertEqual([x['component'] for x in profile['components']], ['owned'])
        self.assertEqual(profile['sdk_optimization'], 'debug')
        self.assertTrue(profile['sdk_task_wrapper'])
        self.build.joinpath('sdkconfig').write_text('CONFIG_COMPILER_OPTIMIZATION_DEBUG=y\nCONFIG_FREERTOS_TASK_FUNCTION_WRAPPER=y\nCONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_ENABLE=y\nCONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL=2\n')
        checked = audit(self.build)
        self.assertEqual(checked['project_translation_units'], 1)
        self.assertEqual(checked['sdk_translation_units'], 2)
        self.assertFalse(checked['wrapper_symbol_verified'])
        options = {}
        for entry in json.loads((self.build/'compile_commands.json').read_text()):
            flags = [x for x in shlex.split(entry['command'])
                     if re.fullmatch(r'-O[0-3gsz]', x)]
            options[Path(entry['file']).name] = flags
        self.assertEqual(options['owned.c'][-1], expected)
        self.assertEqual(options['sdk.c'], ['-Og'])
        self.assertEqual(options['managed.c'], ['-Og'])
        if expected != '-Og':
            self.assertEqual(options['owned.c'], ['-Og', expected])

    def test_performance_private_to_project(self): self.check_mode('performance', '-O2')
    def test_size_private_to_project(self): self.check_mode('size', '-Os')
    def test_default_preserves_sdk_flags(self): self.check_mode('sdk-default', '-Og')

    def damage_command(self, name, suffix):
        p = self.build/'compile_commands.json'
        entries = json.loads(p.read_text())
        entry = next(x for x in entries if Path(x['file']).name == name)
        entry['command'] += suffix
        p.write_text(json.dumps(entries))

    def test_sdk_flag_leak_is_detected(self):
        self.check_mode('performance', '-O2')
        self.damage_command('sdk.c', ' -O2')
        with self.assertRaisesRegex(ValueError, 'SDK/assembly optimization changed'):
            audit(self.build)

    def test_ineffective_project_override_is_detected(self):
        self.check_mode('performance', '-O2')
        self.damage_command('owned.c', ' -Og')
        with self.assertRaisesRegex(ValueError, 'Project optimization is not effective'):
            audit(self.build)

    def test_compiler_assertion_suppression_is_detected(self):
        self.check_mode('size', '-Os')
        self.damage_command('owned.c', ' -DNDEBUG')
        with self.assertRaisesRegex(ValueError, 'Forbidden assertion'):
            audit(self.build)

    def test_other_sdk_configuration_change_is_detected(self):
        self.check_mode('size', '-Os')
        baseline = self.base/'baseline'
        baseline.mkdir()
        original = (self.build/'sdkconfig').read_text()
        (baseline/'sdkconfig').write_text(original)
        (self.build/'sdkconfig').write_text(original+'CONFIG_NEW_FEATURE=y\n')
        with self.assertRaisesRegex(ValueError, 'SDK configuration changed'):
            audit(self.build, baseline)

    def test_external_component_cannot_be_claimed_as_project(self):
        self.check_mode('performance', '-O2')
        p = self.build/'sbb-compiler-profile.json'
        manifest = json.loads(p.read_text())
        manifest['components'].append({'component': 'sdk', 'target': 'sdk_lib', 'path': '../sdk'})
        p.write_text(json.dumps(manifest))
        with self.assertRaisesRegex(ValueError, 'Invalid project component path'):
            audit(self.build)

    def test_external_source_cannot_be_disguised_by_manifest(self):
        self.check_mode('performance', '-O2')
        p = self.build/'sbb-compiler-profile.json'
        manifest = json.loads(p.read_text())
        manifest['components'].append({'component': 'sdk', 'target': 'sdk_lib', 'path': 'app/disguised'})
        p.write_text(json.dumps(manifest))
        self.damage_command('sdk.c', ' -O2')
        with self.assertRaisesRegex(ValueError, 'scope includes an external source'):
            audit(self.build)

    def reject(self, mode, setting, diagnostic):
        p = self.configure(mode, setting)
        self.assertNotEqual(p.returncode, 0)
        self.assertIn(diagnostic, p.stdout+p.stderr)
        self.assertFalse((self.build/'sbb-compiler-profile.json').exists())

    def test_unknown_profile_rejected(self):
        self.reject('turbo', '-DCONFIG_COMPILER_OPTIMIZATION_DEBUG=y',
                    'Unknown SBB_FIRMWARE_OPTIMIZATION')
    def test_sdk_release_feature_profile_rejected(self):
        self.reject('performance', '-DCONFIG_COMPILER_OPTIMIZATION_DEBUG=n',
                    'require SDK Debug')
    def test_missing_task_wrapper_rejected(self):
        self.reject('performance', '-DCONFIG_FREERTOS_TASK_FUNCTION_WRAPPER=n',
                    'require SDK Debug')
    def test_disabled_assertions_rejected(self):
        self.reject('size', '-DCONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_ENABLE=n',
                    'require enabled SDK assertions')
    def test_changed_assertion_level_rejected(self):
        self.reject('size', '-DCONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL=0',
                    'require enabled SDK assertions')

if __name__ == '__main__':
    unittest.main()
