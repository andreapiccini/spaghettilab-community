#!/usr/bin/env python3
"""Enforce explicit C declarations and readable list/control spacing."""

import argparse
import re
from pathlib import Path
import sys

from tree_sitter import Language, Parser
import tree_sitter_c

PARSER = Parser(Language(tree_sitter_c.language()))


def walk(node):
    yield node

    for child in node.named_children:
        yield from walk(child)


def array_dimensions(node):
    return sum(child.type == "array_declarator" for child in walk(node))


def layout_source(source):
    tree = PARSER.parse(source)
    edits = []

    for node in walk(tree.root_node):
        if node.type != "init_declarator":
            continue
        declarator = node.child_by_field_name("declarator")
        value = node.child_by_field_name("value")
        if declarator is None or value is None or array_dimensions(declarator) != 1:
            continue
        if value.type != "initializer_list" or value.has_error:
            continue
        if re.search(rb"(?m)^\s*#", source[value.start_byte : value.end_byte]):
            continue
        entries = [item for item in value.named_children if item.type != "comment"]
        if len(entries) < 2 or any(item.type.startswith("preproc_") for item in entries):
            continue
        has_trailing_comma = any(
            child.type == "," and child.start_byte >= entries[-1].end_byte
            for child in value.children
        )
        if not has_trailing_comma:
            edits.append((entries[-1].end_byte, b","))

    for offset, text in sorted(edits, reverse=True):
        source = source[:offset] + text + source[offset:]

    tree = PARSER.parse(source)
    lines = source.splitlines(keepends=True)
    insertions = set()
    comment_ranges = [
        (node.start_point.row, node.end_point.row)
        for node in walk(tree.root_node)
        if node.type == "comment"
    ]

    for node in walk(tree.root_node):
        if node.type not in ("for_statement", "while_statement", "do_statement"):
            continue
        row = node.start_point.row
        if source.splitlines()[row][: node.start_point.column].strip():
            continue
        anchor = row
        while True:
            attached = [start for start, end in comment_ranges if end == anchor - 1]
            if not attached:
                break
            anchor = min(attached)
        if anchor == 0:
            continue
        previous = lines[anchor - 1].strip()
        if not previous or previous == b"{" or previous.startswith(b"#"):
            continue
        if previous.endswith((b":", b"\\")):
            continue
        insertions.add(anchor)

    for row in sorted(insertions, reverse=True):
        lines.insert(row, b"\n")
    return b"".join(lines)


def findings(source):
    result = []
    tree = PARSER.parse(source)

    for node in walk(tree.root_node):
        if node.type in ("declaration", "field_declaration", "type_definition"):
            if len(node.children_by_field_name("declarator")) > 1:
                result.append((node.start_point.row + 1, "one complete declaration per variable"))
        if node.type == "conditional_expression":
            result.append(
                (node.start_point.row + 1, "replace conditional operator with explicit control")
            )
    for macro in walk(tree.root_node):
        if macro.type not in ("preproc_def", "preproc_function_def"):
            continue
        value = macro.child_by_field_name("value")
        if value is None:
            continue
        body = re.sub(rb"\\\r?\n", b"\n", source[value.start_byte : value.end_byte])
        # Parameter-list fragments contain explicit parameter types, not variable groups.
        if body.lstrip().startswith(b","):
            continue
        wrapped = b"void styleMacro(void) {\n" + body + b";\n}"
        for item in walk(PARSER.parse(wrapped).root_node):
            if item.type == "conditional_expression":
                result.append((value.start_point.row + 1, "macro: replace conditional operator"))
            if item.type in ("declaration", "field_declaration", "type_definition"):
                if len(item.children_by_field_name("declarator")) > 1:
                    result.append((value.start_point.row + 1, "macro: separate declarations"))
    if layout_source(source) != source:
        result.append((1, "list entries or spacing before loops need formatting"))
    return result


def self_test():
    examples = (
        b"typedef struct { unsigned kind, transport; } RadioEvent;",
        b"int read_value(int valid) { return valid ? 1 : 0; }",
        b"#define PICK(value) ((value) ? 1 : 0)\n",
        b"#define DECLARE() do { unsigned a, b; } while (0)\n",
        b"void f(void) {\nunsigned n = 0;\nfor (unsigned i = 0; i < 2; ++i) { n += i; }\n}\n",
    )
    for source in examples:
        if not findings(source):
            raise AssertionError(f"Unreadable example accepted: {source!r}")
    accepted = (
        b"typedef struct { unsigned kind; unsigned transport; } RadioEvent;",
        b"void send_value(unsigned kind, unsigned count);",
        b"const unsigned matrix[2][2] = {{1, 2}, {3, 4}};",
        b"#define PARAMETERS , unsigned limit, unsigned preempt\n",
    )
    for source in accepted:
        if findings(source):
            raise AssertionError(f"Valid explicit declarations refused: {source!r}")
    print("Readable layout self-test: passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--apply", action="store_true")
    mode.add_argument("--check", action="store_true")
    mode.add_argument("--self-test", action="store_true")
    parser.add_argument("files", nargs="*", type=Path)
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    if not args.files:
        parser.error("--apply and --check require source files")
    count = 0

    for path in args.files:
        source = path.read_bytes()
        if args.apply:
            source = layout_source(source)
            path.write_bytes(source)
        for line, message in findings(source):
            print(f"{path}:{line}: {message}")
            count += 1
    print(f"Readable layout: {len(args.files)} files, {count} findings")
    return int(bool(count))


if __name__ == "__main__":
    sys.exit(main())
