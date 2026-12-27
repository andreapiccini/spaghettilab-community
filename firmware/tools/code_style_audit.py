#!/usr/bin/env python3
"""Reject unbraced control bodies and multiple C statements on one line."""

import argparse
from collections import Counter
from pathlib import Path
import re
import sys

LEXER = re.compile(
    r'(?P<string>(?:u8|u|U|L)?"(?:\\.|[^"\\])*"|(?:u|U|L)?\'(?:\\.|[^\'\\])*\')'
    r"|(?P<comment>/\*.*?\*/|//(?:\\\n|[^\n])*)"
    r"|(?P<id>[A-Za-z_][A-Za-z_0-9]*)|(?P<space>\s+)|(?P<other>.)",
    re.S,
)


def tokens(source):
    return [
        match for match in LEXER.finditer(source) if match.lastgroup not in ("comment", "space")
    ]


def closing_parenthesis(items, opening):
    depth = 1
    for index in range(opening + 1, len(items)):
        value = items[index].group()
        depth += (value == "(") - (value == ")")
        if depth == 0:
            return index
    return None


def control_findings(source):
    items = tokens(source)
    findings = []
    brace_stack = []
    opening_brace = {}
    for index, item in enumerate(items):
        if item.group() == "{":
            brace_stack.append(index)
        elif item.group() == "}" and brace_stack:
            opening_brace[index] = brace_stack.pop()
    for index, item in enumerate(items):
        keyword = item.group()
        if item.lastgroup != "id":
            continue
        following = index + 1
        if keyword in ("if", "for", "while", "switch"):
            if following >= len(items) or items[following].group() != "(":
                continue
            end = closing_parenthesis(items, following)
            if end is None:
                continue
            following = end + 1
            # The trailing while in do { ... } while (...) is not a new loop body.
            if keyword == "while" and index and items[index - 1].group() == "}":
                opening = opening_brace.get(index - 1)
                if opening is not None and opening and items[opening - 1].group() == "do":
                    continue
        elif keyword == "else":
            if following < len(items) and items[following].group() == "if":
                continue
        elif keyword != "do":
            continue
        if following >= len(items) or items[following].group() != "{":
            line = source.count("\n", 0, item.start()) + 1
            findings.append((line, f"{keyword} body requires braces"))
    return findings


def audit_text(source):
    ordinary = list(source)
    findings = []
    lines = source.splitlines(keepends=True)
    line_index = 0
    offset = 0
    while line_index < len(lines):
        text = lines[line_index]
        start = offset
        first_line = line_index + 1
        line_index += 1
        offset += len(text)
        if not text.lstrip().startswith("#"):
            continue
        while text.rstrip("\n").endswith("\\") and line_index < len(lines):
            text += lines[line_index]
            offset += len(lines[line_index])
            line_index += 1
        for index in range(start, offset):
            if ordinary[index] != "\n":
                ordinary[index] = " "
        logical = text.replace("\\\n", "")
        header = re.match(r"\s*#\s*define\s+\w+", logical)
        if header is not None:
            body_start = header.end()
            if body_start < len(logical) and logical[body_start] == "(":
                depth = 1
                body_start += 1
                while depth and body_start < len(logical):
                    depth += (logical[body_start] == "(") - (logical[body_start] == ")")
                    body_start += 1
            for _, message in control_findings(logical[body_start:]):
                findings.append((first_line, "macro: " + message))
    findings.extend(control_findings("".join(ordinary)))

    # Semicolons in a for header separate clauses, not adjacent statements.
    items = tokens(source)
    header_semicolons = set()
    for index, item in enumerate(items):
        if item.lastgroup == "id" and item.group() == "for":
            opening = index + 1
            if opening < len(items) and items[opening].group() == "(":
                closing = closing_parenthesis(items, opening)
                if closing is not None:
                    header_semicolons.update(
                        value.start() for value in items[opening:closing] if value.group() == ";"
                    )
    separators = Counter(
        source.count("\n", 0, item.start()) + 1
        for item in items
        if item.lastgroup == "other"
        and item.group() == ";"
        and item.start() not in header_semicolons
    )
    findings.extend(
        (line, "multiple statements on one line") for line, count in separators.items() if count > 1
    )
    return sorted(set(findings))


def self_test():
    assert audit_text("if (row >= 16) return SYS_INVALID_VALUE;\n")
    assert audit_text("(void)shutdown(IO_TIMEOUT);return 1;\n")
    assert audit_text("#define CHECK(x) if (x) return;\n")
    assert not audit_text("if (row >= 16)\n{\n    return SYS_INVALID_VALUE;\n}\n")
    assert not audit_text("for (int i = 0; i < 2; ++i)\n{\n    work();\n}\n")
    assert not audit_text('const char *text = ";; if (x)"; /* ; ; */\n')
    assert not audit_text("do\n{\n    work();\n} while (ready());\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()
    self_test()
    count = 0
    for name in args.files:
        for line, message in audit_text(Path(name).read_text()):
            print(f"{name}:{line}: {message}")
            count += 1
    print(f"Control style: {len(args.files)} files, {count} violations")
    return int(count != 0)


if __name__ == "__main__":
    sys.exit(main())
