#!/usr/bin/env python3
"""arch-19: docs-size ratchet guard for docs/**/*.md + README.

arch-14 budgets the entry TUs, arch-15 every src/**/*.c
module, arch-16 every header, arch-17 every UI/design
component and arch-18 every test, but none of them budgets
the documentation. An architecture doc can accrete topic by
topic into a god-doc -- the single-file shape the organised
library/module split exists to prevent, rebuilt in prose --
while every existing guard stays green. Measured on main
fe3417d: 13 docs/**/*.md plus README.md, largest
docs/components/design06-rooms-panel.md at 145 lines /
8417 bytes, next docs/architecture/c-modules.md 122/6767.

The contract, machine-checked over exactly that file set:

* every doc stays at or under a global cap of 160 lines
  AND 9000 bytes (bytes close the long-line stuffing
  evasion), just above today's largest doc; no doc needs
  a grandfathered pin today, so PINNED starts empty;
* a doc over the cap fails until it is split by topic --
  the expected answer, mirroring the module split -- or
  pinned in PINNED at its exact landed size with a named
  reason in the same commit; pinned is not exempt:
  growing past the pin fails, and shrinking well below it
  fails until the pin is tightened in the same push, so
  headroom cannot quietly accumulate (the ratchet tooth);
* a pinned doc that disappears fails, and a pinned doc
  that shrinks under the cap must drop its pin in that
  push, so PINNED always names exactly the over-cap set.

This guard itself stays under arch-18's 200-line /
9000-byte test cap, so it needs no arch18 pin.

Scope limit, named: this pins size only. Whether a doc is
accurate stays with its author and reviewers; run.sh
wiring for every test stays arch-06. On a rebase over a
peer push that grew a doc, re-pin to the true merged size
and name whose growth it is -- never loosen silently.

Synthetic negative controls run first, so a broken
checker cannot pass vacuously.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

PATTERNS = ("docs/**/*.md", "README.md")

LINE_CAP = 160
BYTE_CAP = 9000

# doc -> (line pin, byte pin) for docs over the cap, exact
# landed sizes with a named reason in the pinning commit.
# Empty on main fe3417d: largest doc is 145 lines.
PINNED = {}

# How far a pinned doc may shrink below its pin before the
# pin must be tightened in the same push (ratchet tooth),
# matching arch-18's test slack.
LINE_SLACK = 8
BYTE_SLACK = 512

# Floor below today's 14 docs, so a collapsed glob cannot
# pass vacuously even if PINNED were gutted with it.
MIN_DOCS = 12


def line_count(data):
    lines = data.count(b"\n")
    if data and not data.endswith(b"\n"):
        lines += 1
    return lines


def check(docs, pinned, min_docs=0):
    """docs: {path: bytes}; pinned as PINNED.

    Returns a list of problem strings; empty means the
    contract holds.
    """
    problems = []
    if len(docs) < min_docs:
        problems.append(
            "only %d docs found (floor %d); glob or tree "
            "collapsed" % (len(docs), min_docs))
    for path in sorted(set(pinned) - set(docs)):
        problems.append(
            "%s: pinned doc missing -- remove its PINNED "
            "entry in this push if the doc is gone" % path)
    for path in sorted(docs):
        data = docs[path]
        lines = line_count(data)
        nbytes = len(data)
        if not data:
            problems.append("%s: empty doc" % path)
            continue
        if path in pinned:
            line_pin, byte_pin = pinned[path]
            if lines > line_pin or nbytes > byte_pin:
                problems.append(
                    "%s: %d lines/%d bytes over pin %d/%d "
                    "-- split it by topic, or raise the pin "
                    "in tests/arch19_docs_size_ratchet_guard.py"
                    " with a named reason in this commit"
                    % (path, lines, nbytes, line_pin, byte_pin))
            if lines <= LINE_CAP and nbytes <= BYTE_CAP:
                problems.append(
                    "%s: now under the %d-line/%d-byte cap "
                    "-- remove its PINNED entry in this push"
                    % (path, LINE_CAP, BYTE_CAP))
            elif (line_pin - lines > LINE_SLACK
                    or byte_pin - nbytes > BYTE_SLACK):
                problems.append(
                    "%s: pin %d/%d is well over actual %d/%d "
                    "-- tighten the ratchet in this push"
                    % (path, line_pin, byte_pin, lines, nbytes))
        elif lines > LINE_CAP or nbytes > BYTE_CAP:
            problems.append(
                "%s: %d lines/%d bytes over cap %d/%d -- "
                "split it by topic, or pin it in "
                "tests/arch19_docs_size_ratchet_guard.py "
                "with a named reason in this commit"
                % (path, lines, nbytes, LINE_CAP, BYTE_CAP))
    return problems


def synthetic_controls():
    """Each negative case must be caught; positive must pass."""
    pinned = {"docs/big.md": (200, 10000)}
    small = b"x\n" * 10
    big = (b"y" * 49 + b"\n") * 200  # 200 lines, 10000 bytes
    good = {"docs/small.md": small, "docs/big.md": big}
    cases = [
        ("positive", good, pinned, 0, False),
        ("unpinned over line cap",
         {"docs/small.md": b"x\n" * 161,
          "docs/big.md": big}, pinned, 0, True),
        ("unpinned over byte cap (long-line stuffing)",
         {"docs/small.md": b"z" * 9001 + b"\n",
          "docs/big.md": big}, pinned, 0, True),
        ("pinned over pin",
         {"docs/small.md": small,
          "docs/big.md": big + b"y\n"}, pinned, 0, True),
        ("pinned doc missing",
         {"docs/small.md": small}, pinned, 0, True),
        ("pinned now under cap, pin stale",
         {"docs/small.md": small,
          "docs/big.md": small}, pinned, 0, True),
        ("stale pin slack (ratchet tooth)",
         good, {"docs/big.md": (240, 12000)}, 0, True),
        ("empty doc",
         {"docs/small.md": b"",
          "docs/big.md": big}, pinned, 0, True),
        ("doc floor", good, pinned, 99, True),
    ]
    failures = []
    for name, docs, case_pinned, floor, expect in cases:
        problems = check(docs, case_pinned, floor)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append(
                "synthetic %r wrongly flagged: %s"
                % (name, problems))
    return failures


def main():
    failures = synthetic_controls()
    docs = {}
    for pattern in PATTERNS:
        for path in sorted(ROOT.glob(pattern)):
            if path.is_file():
                docs[path.relative_to(ROOT).as_posix()] = \
                    path.read_bytes()
    failures.extend(check(docs, PINNED, MIN_DOCS))
    if failures:
        for failure in failures:
            print("arch19-docs-size-ratchet FAIL: %s" % failure)
        return 1
    largest = max(docs, key=lambda p: line_count(docs[p]))
    print("arch19-docs-size-ratchet-ok (%d docs, %d pinned, "
          "largest %s %d lines)"
          % (len(docs), len(PINNED), largest,
             line_count(docs[largest])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
