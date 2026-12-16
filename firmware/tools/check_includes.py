#!/usr/bin/env python3
"""Refuse SDK includes above the HAL.

Backlog: FND-06. Manual 11 "struttura_progetto", dependency rule 3: no module
above hal/ may include a file of the SDK (or of platform/ / bsp/).

Reads every *.c and *.h under app/ middleware/ hal/ lib/ and prints
    <path>:<line>: SDK include not allowed above hal: <line text>
for each forbidden line. Exit code 1 if at least one is found, 0 otherwise.
Python 3, no external libraries.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
FOLDERS = ("app", "middleware", "hal", "lib")
# '#include' followed by an SDK header prefix, with "..." or <...>.
FORBIDDEN = re.compile(
    r'^\s*#\s*include\s*[<"](esp_|freertos/|driver/|soc/|sdkconfig)')


def main() -> int:
    root = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT
    bad = 0
    for folder in FOLDERS:
        base = root / folder
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix not in (".c", ".h") or not path.is_file():
                continue
            # lib/generated and third-party libraries are generated/vendored.
            text = path.read_text(errors="replace").splitlines()
            for number, line in enumerate(text, start=1):
                if FORBIDDEN.match(line):
                    rel = path.relative_to(root)
                    print(f"{rel}:{number}: SDK include not allowed above hal: "
                          f"{line.strip()}")
                    bad += 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
