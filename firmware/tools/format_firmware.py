#!/usr/bin/env python3
"""Check or apply the firmware's mechanical source formatting."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys

REPOSITORY = Path(__file__).resolve().parents[2]
EXCLUDED = (
    "firmware/tools/evidence/",
    "firmware/lib/generated/",
    "firmware/lib/nanopb/",
    "firmware/lib/libcanard/",
    "firmware/lib/o1heap/",
    "firmware/lib/public_regulated_data_types/",
)
C_SUFFIXES = {".c", ".h", ".inc", ".cpp", ".hpp"}


def sources():
    """Use Git's reviewed file inventory; never rewrite untracked user files."""
    result = subprocess.check_output(["git", "ls-files", "-z", "firmware"], cwd=REPOSITORY)
    names = {name for name in result.decode().split("\0") if name}
    names.add("firmware/tools/format_firmware.py")
    return sorted(name for name in names if not name.startswith(EXCLUDED))


def executable(environment, fallback, expected):
    command = os.environ.get(environment) or shutil.which(fallback)
    if not command:
        raise RuntimeError(f"Missing {fallback}; install tools/requirements-format.txt")
    version = subprocess.check_output([command, "--version"], text=True)
    if expected not in version:
        raise RuntimeError(f"Expected {fallback} {expected}; got {version.strip()}")
    return command


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--check", action="store_true", help="report formatting differences")
    mode.add_argument("--apply", action="store_true", help="format reviewed project files")
    args = parser.parse_args()
    names = sources()
    c_files = [name for name in names if Path(name).suffix in C_SUFFIXES]
    python_files = [name for name in names if Path(name).suffix == ".py"]
    clang_format = executable("CLANG_FORMAT", "clang-format", "19.1.7")
    black = executable("BLACK", "black", "25.1.0")
    commands = [[sys.executable, "firmware/tools/readable_layout.py", "--self-test"]]
    if args.apply:
        commands.append([sys.executable, "firmware/tools/readable_layout.py", "--apply"] + c_files)
    commands += [
        [clang_format, "--style=file"]
        + (["--dry-run", "--Werror"] if args.check else ["-i"])
        + c_files,
        [black, "--line-length", "100", "--target-version", "py310"]
        + (["--check"] if args.check else [])
        + python_files,
    ]
    commands.append([sys.executable, "firmware/tools/readable_layout.py", "--check"] + c_files)
    commands.append([sys.executable, "firmware/tools/code_style_audit.py"] + c_files)
    failed = False
    for command in commands:
        failed |= subprocess.run(command, cwd=REPOSITORY).returncode != 0
    print(f"Reviewed {len(c_files)} C/header/fragments and {len(python_files)} Python files")
    return int(failed)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, RuntimeError) as error:
        print(error, file=sys.stderr)
        sys.exit(2)
