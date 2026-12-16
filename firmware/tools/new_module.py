#!/usr/bin/env python3
"""Create an empty module from the module template.

Backlog: FND-01 (see manual 11 "struttura_progetto" section "Un modulo").

Usage:
    tools/new_module.py <group> <name>      # group = app | middleware | lib
    tools/new_module.py hal <family>        # HAL family: header only, no .c

A module is a folder named after the module with exactly four files:
    <group>/<name>/CMakeLists.txt
    <group>/<name>/include/<name>.h
    <group>/<name>/<name>.c
    test/<name>/test_<name>.c
A HAL family has the CMakeLists.txt and include/hal_<family>.h only.
Existing files are never overwritten.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

CMAKE = """# Module {name} ({group}). Backlog: FND-01, build macro from FND-04.
include(${{CMAKE_CURRENT_LIST_DIR}}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common)
"""

HEADER = """/**
 * @file {name}.h
 * @brief Public interface of the {name} module.
 *
 * Backlog: FND-01 (empty module). Functions are added by later tickets,
 * see manual 11 "interfacce_blocchi".
 */
#pragma once

#include "error_code.h"

/** Initialise the module. Backlog: FND-01. Always returns ERR_OK for now. */
ErrorCode {name}_init(void);
"""

SOURCE = """/**
 * @file {name}.c
 * @brief Implementation of the {name} module.
 *
 * Backlog: FND-01 (empty module). Everything not declared in the header
 * must stay static.
 */
#include "{name}.h"

/* Backlog: FND-01. */
ErrorCode {name}_init(void)
{{
    return ERR_OK;
}}
"""

TEST = """/**
 * @file test_{name}.c
 * @brief Unit tests of the {name} module.
 *
 * Backlog: FND-01 (one test that calls {name}_init). Later tickets add one
 * test per acceptance row.
 */
#include "unity.h"
#include "test_support.h"
#include "{name}.h"

void setUp(void)
{{
    test_reset_all();
}}

void tearDown(void)
{{
}}

/* Backlog: FND-01. */
static void test_init_returns_ok(void)
{{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, {name}_init());
}}

int main(void)
{{
    UNITY_BEGIN();
    RUN_TEST(test_init_returns_ok);
    return UNITY_END();
}}
"""

HAL_CMAKE = """# HAL family {name} (header only). Backlog: FND-01, HAL-01.
# The functions are implemented by platform/sim and platform/<micro>.
include(${{CMAKE_CURRENT_LIST_DIR}}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common)
"""

HAL_HEADER = """/**
 * @file hal_{name}.h
 * @brief HAL family "{name}".
 *
 * Backlog: FND-01 (empty family), functions declared by HAL-01.
 */
#pragma once

#include "error_code.h"
"""


def write(path: pathlib.Path, text: str) -> None:
    if path.exists():
        print(f"keep  {path.relative_to(ROOT)}")
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)
    print(f"write {path.relative_to(ROOT)}")


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 1
    group, name = sys.argv[1], sys.argv[2]
    if group == "hal":
        base = ROOT / "hal" / name
        write(base / "CMakeLists.txt", HAL_CMAKE.format(name=name))
        write(base / "include" / f"hal_{name}.h", HAL_HEADER.format(name=name))
        return 0
    if group not in ("app", "middleware", "lib"):
        print(f"unknown group {group}")
        return 1
    base = ROOT / group / name
    fmt = {"group": group, "name": name}
    write(base / "CMakeLists.txt", CMAKE.format(**fmt))
    write(base / "include" / f"{name}.h", HEADER.format(**fmt))
    write(base / f"{name}.c", SOURCE.format(**fmt))
    write(ROOT / "test" / name / f"test_{name}.c", TEST.format(**fmt))
    return 0


if __name__ == "__main__":
    sys.exit(main())
