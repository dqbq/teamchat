#!/usr/bin/env python3
"""arch-21: golden-fixture size ratchet for tests/golden/*.txt.

arch-14..20 budget entry TUs, src modules, headers,
components, tests, docs and automation, but arch-20 names
the one remaining hole itself: tests/golden/*.txt is still
unbudgeted. It is the only .txt set in the repo, so this
closes size coverage over every tracked file. A fixture
freezes behaviour byte-for-byte, which makes it the easiest
place to paste ever more frozen output instead of splitting
by endpoint -- the single-file shape the organised
library/module split exists to prevent, rebuilt as data.
Measured on main d3b0601: 6 fixtures, largest cli.txt at
15 lines / 447 bytes, then page-markers.txt 12 / 149.

The contract, machine-checked over exactly that file set:

* every fixture stays at or under a global cap of 24 lines
  AND 768 bytes (bytes close the long-line stuffing
  evasion), with headroom over today's largest fixture;
* a fixture that legitimately outgrows the cap gets a
  named ceiling in BUDGETS with a reason in the same
  commit -- splitting by endpoint/concern, the existing
  per-endpoint fixture shape, is the expected answer, a
  budget is the deliberate exception (empty today: no
  fixture is over the cap, so none is grandfathered);
* a budgeted fixture that shrinks well below its ceiling
  fails until the ceiling is tightened in the same push,
  so headroom cannot quietly accumulate (ratchet tooth);
* a budgeted fixture that disappears fails, and one now
  under the global cap must drop its BUDGETS entry, so
  BUDGETS names exactly the over-cap set.

This guard itself stays under arch-18's 200-line /
9000-byte test cap, so it needs no arch18 pin.

Scope limit, named: size only; fixture shape/drift stays
with test01_golden_drift.py and the byte diffs in run.sh.
On a rebase over a peer push past the cap, split-or-budget
is that push's to name -- never loosen silently. Synthetic
negative controls run first, so a broken checker cannot
pass vacuously.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

PATTERNS = ("tests/golden/*.txt",)

LINE_CAP = 24
BYTE_CAP = 768

# fixture -> (line ceiling, byte ceiling) over the cap.
# Empty on main d3b0601: largest is cli.txt, 15/447.
BUDGETS = {}

# Shrinkage below a ceiling that forces tightening.
LINE_SLACK = 16
BYTE_SLACK = 512

# Floor at today's 6 fixtures, so a collapsed glob cannot
# pass vacuously.
MIN_FILES = 6


def line_count(data):
    lines = data.count(b"\n")
    if data and not data.endswith(b"\n"):
        lines += 1
    return lines


def check(files, budgets, min_files=0):
    """files: {path: bytes}; budgets as BUDGETS.

    Returns a list of problem strings; empty means the
    contract holds.
    """
    problems = []
    if len(files) < min_files:
        problems.append(
            "only %d golden fixtures found (floor %d); "
            "glob or tree collapsed"
            % (len(files), min_files))
    for path in sorted(set(budgets) - set(files)):
        problems.append(
            "%s: budgeted fixture missing -- remove its "
            "BUDGETS entry in this push if it is gone" % path)
    for path in sorted(files):
        data = files[path]
        lines = line_count(data)
        nbytes = len(data)
        if not data:
            problems.append("%s: empty golden fixture" % path)
            continue
        if path in budgets:
            line_ceil, byte_ceil = budgets[path]
            if lines > line_ceil or nbytes > byte_ceil:
                problems.append(
                    "%s: %d lines/%d bytes over ceiling "
                    "%d/%d -- split it by endpoint/concern, "
                    "or raise the ceiling in tests/"
                    "arch21_golden_size_ratchet_guard.py "
                    "with a named reason in this commit"
                    % (path, lines, nbytes,
                       line_ceil, byte_ceil))
            if lines <= LINE_CAP and nbytes <= BYTE_CAP:
                problems.append(
                    "%s: now under the %d-line/%d-byte cap "
                    "-- remove its BUDGETS entry in this push"
                    % (path, LINE_CAP, BYTE_CAP))
            elif (line_ceil - lines > LINE_SLACK
                    or byte_ceil - nbytes > BYTE_SLACK):
                problems.append(
                    "%s: ceiling %d/%d is well over actual "
                    "%d/%d -- tighten the ratchet in this push"
                    % (path, line_ceil, byte_ceil,
                       lines, nbytes))
        elif lines > LINE_CAP or nbytes > BYTE_CAP:
            problems.append(
                "%s: %d lines/%d bytes over cap %d/%d -- "
                "split it by endpoint/concern, or budget it "
                "in tests/arch21_golden_size_ratchet_guard.py"
                " with a named reason in this commit"
                % (path, lines, nbytes, LINE_CAP, BYTE_CAP))
    return problems


def synthetic_controls():
    """Each negative case must be caught; positive must pass."""
    budgets = {"tests/golden/cli.txt": (40, 1200)}
    small = b"x\n" * 3
    big = (b"y" * 29 + b"\n") * 30  # 30 lines, 900 bytes
    good = {"tests/golden/api-rooms.txt": small,
            "tests/golden/cli.txt": big}
    cases = [
        ("positive", good, budgets, 0, False),
        ("unbudgeted over line cap",
         {"tests/golden/x.txt": b"x\n" * 25,
          "tests/golden/cli.txt": big}, budgets, 0, True),
        ("unbudgeted over byte cap (long-line stuffing)",
         {"tests/golden/x.txt": b"z" * 769 + b"\n",
          "tests/golden/cli.txt": big}, budgets, 0, True),
        ("budgeted over ceiling",
         {"tests/golden/api-rooms.txt": small,
          "tests/golden/cli.txt": big + b"y\n" * 11},
         budgets, 0, True),
        ("budgeted fixture missing",
         {"tests/golden/api-rooms.txt": small},
         budgets, 0, True),
        ("budgeted now under cap, entry stale",
         {"tests/golden/api-rooms.txt": small,
          "tests/golden/cli.txt": small}, budgets, 0, True),
        ("stale ceiling slack (ratchet tooth)",
         good, {"tests/golden/cli.txt": (90, 4000)},
         0, True),
        ("empty fixture",
         {"tests/golden/api-rooms.txt": b"",
          "tests/golden/cli.txt": big}, budgets, 0, True),
        ("fixture floor", good, budgets, 99, True),
    ]
    failures = []
    for name, files, case_budgets, floor, expect in cases:
        problems = check(files, case_budgets, floor)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append(
                "synthetic %r wrongly flagged: %s"
                % (name, problems))
    return failures


def main():
    failures = synthetic_controls()
    files = {}
    for pattern in PATTERNS:
        for path in sorted(ROOT.glob(pattern)):
            if path.is_file():
                files[path.relative_to(ROOT).as_posix()] = \
                    path.read_bytes()
    failures.extend(check(files, BUDGETS, MIN_FILES))
    if failures:
        for failure in failures:
            print("arch21-golden-size-ratchet FAIL: %s"
                  % failure)
        return 1
    largest = max(files, key=lambda p: line_count(files[p]))
    print("arch21-golden-size-ratchet-ok (%d fixtures, "
          "%d budgeted, largest %s %d lines)"
          % (len(files), len(BUDGETS), largest,
             line_count(files[largest])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
