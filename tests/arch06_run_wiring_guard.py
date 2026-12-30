#!/usr/bin/env python3
"""arch-06: run.sh wiring guard.

CI runs exactly one thing: `sh run.sh`. Every other guard in this
tree protects a surface that run.sh already reaches -- module
boundaries, header completeness, entry-point symbols -- but none
of them protects reachability itself. A new test file, or a new
src/**/*.c module, that lands without a run.sh line is never run
or compiled in CI, yet its commit still goes green: the slice
looks proven and is not. The mirror drift is a rename that leaves
run.sh pointing at a path that no longer exists, which only
surfaces as a confusing shell failure (or, for a compile line
nobody reads closely, gets "fixed" by deleting the line and the
coverage with it).

The contract is total in both directions:

* every top-level tests/*.{py,js,c} file is named on a
  non-comment run.sh line (executed or compiled), and
* every src/**/*.c module is named on a non-comment run.sh line
  (compiled into a binary or a unit test), and
* every tests/... or src/... path named on a non-comment run.sh
  line exists in the tree.

Comment lines cannot fake wiring: a path mentioned only in a
run.sh comment counts as unwired, because the shell never runs
it. Fixtures under tests/golden/ are data, not executable tests
(some are reached through a dynamically built path), so they are
exempt from the must-be-named rule but still satisfy the
must-exist rule when named literally.

This guard wires itself: it is a tests/*.py file, so deleting
its own run.sh line fails it -- while it still runs. Synthetic
negative controls run first, and floors on the test/module
counts keep a collapsed glob from passing vacuously.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# Floors sit below today's counts (134 top-level tests, 28 src
# modules) so ordinary growth passes, but a collapsed glob or a
# mass deletion cannot pass silently.
MIN_TESTS = 100
MIN_SRC = 20

REF = re.compile(r"(?:tests|src)/[A-Za-z0-9_./-]+")


def refs_of(run_text):
    """Paths named on non-comment lines of run.sh."""
    lines = [line for line in run_text.splitlines()
             if not line.lstrip().startswith("#")]
    # A trailing slash is a directory prefix of a dynamically
    # built path (tests/golden/'+fname); normalise it away. It
    # can satisfy must-exist as a directory, never must-be-wired
    # for a file, since no test/module path equals a directory.
    return {ref.rstrip("/.,;:)") for ref in REF.findall("\n".join(lines))}


def check(run_text, test_files, src_files, existing,
          min_tests=0, min_src=0):
    """test_files/src_files/existing: sets of relative paths."""
    fails = []
    if len(test_files) < min_tests:
        fails.append("only %d top-level tests found (floor %d); "
                     "glob or tree collapsed"
                     % (len(test_files), min_tests))
    if len(src_files) < min_src:
        fails.append("only %d src modules found (floor %d); "
                     "glob or tree collapsed"
                     % (len(src_files), min_src))
    refs = refs_of(run_text)
    for path in sorted(test_files - refs):
        fails.append("%s is never named in run.sh; CI would "
                     "never run it" % path)
    for path in sorted(src_files - refs):
        fails.append("%s is never named in run.sh; CI would "
                     "never compile it" % path)
    for ref in sorted(refs - existing):
        fails.append("run.sh names %s, which does not exist; "
                     "stale wiring after a rename/removal" % ref)
    return fails


def self_test():
    """Negative controls: the guard must catch each drift."""
    tests = {"tests/a_test.py", "tests/b.test.js"}
    src = {"src/api/a.c", "src/db/b.c"}
    existing = tests | src | {"tests/golden/cli.txt", "tests/golden"}
    good = ("# tests/ghost.py mentioned in a comment only\n"
            "python3 tests/a_test.py\n"
            "node tests/b.test.js\n"
            "cc -o /tmp/a src/api/a.c src/db/b.c\n"
            "diff tests/golden/cli.txt /tmp/cli.norm\n"
            "want = open('tests/golden/'+fname).read()\n")
    assert check(good, tests, src, existing) == [], \
        check(good, tests, src, existing)

    # A test whose only mention is a comment is unwired.
    broken = good.replace("python3 tests/a_test.py\n", "")
    assert any("tests/a_test.py" in f and "never run" in f
               for f in check(broken, tests, src, existing))

    # A module dropped from every compile line is unwired.
    broken = good.replace(" src/db/b.c", "")
    assert any("src/db/b.c" in f and "never compile" in f
               for f in check(broken, tests, src, existing))

    # A stale path after a rename fails, even beside good wiring.
    broken = good + "python3 tests/renamed_away.py\n"
    assert any("renamed_away" in f and "does not exist" in f
               for f in check(broken, tests, src, existing))

    # A similarly-named file does not satisfy wiring by prefix:
    # tests/a_test.py.bak in run.sh is not tests/a_test.py.
    broken = good.replace("tests/a_test.py", "tests/a_test.py.bak")
    assert any("tests/a_test.py is never" in f
               for f in check(broken, tests, src, existing))

    # Floors catch a collapsed glob.
    assert any("floor" in f for f in
               check(good, tests, src, existing, min_tests=99))
    assert any("floor" in f for f in
               check(good, tests, src, existing, min_src=99))


def main():
    self_test()
    test_files = {str(p.relative_to(ROOT))
                  for p in ROOT.glob("tests/*")
                  if p.is_file() and p.suffix in (".py", ".js", ".c")}
    src_files = {str(p.relative_to(ROOT))
                 for p in ROOT.glob("src/**/*.c")}
    existing = {str(p.relative_to(ROOT))
                for base in ("tests", "src")
                for p in (ROOT / base).rglob("*")}
    existing |= {"tests", "src"}
    run_text = (ROOT / "run.sh").read_text()
    fails = check(run_text, test_files, src_files, existing,
                  MIN_TESTS, MIN_SRC)
    if fails:
        print("arch06-run-wiring-guard FAIL")
        for fail in fails:
            print(" -", fail)
        return 1
    print("arch06-run-wiring-guard-ok %d tests and %d src "
          "modules wired in run.sh, no stale paths"
          % (len(test_files), len(src_files)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
