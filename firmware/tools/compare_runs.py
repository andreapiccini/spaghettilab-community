#!/usr/bin/env python3
"""VM-07: validate 10 s of counter output and optionally compare PC/board.

compare_runs.py --run build/sim/platform/sim/backbone_twin build/sim/demo/counter.sbp
compare_runs.py pc.txt [board.txt]
Only lines in the form 'time_us topic value' are trace records.
"""
import argparse
import pathlib
import re
import subprocess


def parse(text):
    rows = [
        tuple(map(int, m.groups()))
        for line in text.splitlines()
        if (m := re.fullmatch(r"\s*(\d+)\s+(\d+)\s+(\d+)\s*", line))
    ]
    if not 99 <= len(rows) <= 101:
        raise ValueError(f"expected 100 ± 1 publications, got {len(rows)}")
    for i, (time, topic, value) in enumerate(rows):
        if topic != 256 or value != i + 1:
            raise ValueError(f"sample {i}: expected topic 256 value {i + 1}, got {topic} {value}")
        if abs(time - i * 100000) > 1000:
            raise ValueError(f"sample {i}: timestamp {time} outside ±1 ms")
    return rows


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("trace", type=pathlib.Path)
    p.add_argument("board", nargs="?", type=pathlib.Path)
    p.add_argument("--run")
    args = p.parse_args()
    text = (
        subprocess.check_output([args.run, str(args.trace)], text=True)
        if args.run
        else args.trace.read_text()
    )
    rows = parse(text)
    if args.board:
        board = parse(args.board.read_text())
        if len(board) != len(rows):
            raise ValueError("different sample counts")
        for pc, b in zip(rows, board):
            if pc[1:] != b[1:] or abs(pc[0] - b[0]) > 1000:
                raise ValueError(f"PC/board mismatch: {pc} / {b}")
    print(f"OK: {len(rows)} publications, counter and timestamps within tolerance")


if __name__ == "__main__":
    main()
