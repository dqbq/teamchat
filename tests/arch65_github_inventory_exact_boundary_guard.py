#!/usr/bin/env python3
"""arch-65: .github inventory-exact boundary guard.

arch-62/63/64 made the workflow's top-level, job-level
and step-level key sets exact, and arch-36 pins exactly
one workflow file, .github/workflows/ci.yml -- but every
arch-22..64 guard reads only .github/workflows/*.yml.
The rest of .github/ is uninventoried: a dependabot.yml
(auto-PRs against the pinned actions), a composite
action under .github/actions/, a CODEOWNERS or
FUNDING.yml, or a stray file in workflows/ subdirs
passes every exact guard while GitHub adopts that
automation surface beside the one judge this project
trusts. Exact twin of arch-64, one level up at the
.github/ tree's own inventory.

Contract: the .github/ tree, walked without following
symlinks, contains exactly the directory workflows/
and the regular file workflows/ci.yml, nothing else --
no extra file, directory, symlink or special file, at
any depth, hidden or not, case-exact. .github/ itself
must be a real directory, not a symlink. Limit:
declared, not measured -- ci.yml's contents stay
arch-22..64's contract, and a genuine new .github/
surface (dependabot, CODEOWNERS) names itself here,
same commit. Controls first, arch-18 cap (200/9000).
"""
import os, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXACT = [("workflows", "dir"), ("workflows/ci.yml", "file")]

def check(entries):
    """entries: [(relpath, kind)] under .github/, any order.
    Returns problems; the inventory must be exactly EXACT."""
    got = sorted(entries)
    if got == sorted(EXACT):
        return []
    return [".github inventory must be exactly %r, got %r -- "
            "no unreviewed dependabot/composite-action/"
            "CODEOWNERS/stray surface" % (sorted(EXACT), got)]

def inventory(base):
    """Walk base (.github/) without following symlinks.
    Returns (entries, problems)."""
    if base.is_symlink():
        return [], [".github is a symlink, not a directory"]
    if not base.is_dir():
        return [], [".github directory missing"]
    entries, problems, stack = [], [], [base]
    while stack:
        current = stack.pop()
        try:
            children = sorted(os.scandir(current),
                                key=lambda e: e.name)
        except OSError as exc:
            problems.append("%s: unreadable: %s" % (current, exc))
            continue
        for child in children:
            rel = pathlib.Path(child.path).relative_to(
                base).as_posix()
            if child.is_symlink():
                entries.append((rel, "link"))
            elif child.is_dir(follow_symlinks=False):
                entries.append((rel, "dir"))
                stack.append(pathlib.Path(child.path))
            elif child.is_file(follow_symlinks=False):
                entries.append((rel, "file"))
            else:
                entries.append((rel, "other"))
    return entries, problems

def synthetic_controls():
    """Each negative case must be caught."""
    exact = list(EXACT)
    cases = [
        ("exact", exact, False),
        ("reversed", list(reversed(exact)), False),
        ("dependabot", exact + [("dependabot.yml", "file")],
         True),
        ("composite action", exact + [("actions", "dir"),
         ("actions/x", "dir"),
         ("actions/x/action.yml", "file")], True),
        ("codeowners", exact + [("CODEOWNERS", "file")], True),
        ("extra workflow", exact + [("workflows/ci.yaml",
         "file")], True),
        ("nested stray", exact + [("workflows/sub", "dir"),
         ("workflows/sub/x.yml", "file")], True),
        ("hidden file", exact + [(".hidden", "file")], True),
        ("empty dir", exact + [("ISSUE_TEMPLATE", "dir")],
         True),
        ("symlink ci", [("workflows", "dir"),
         ("workflows/ci.yml", "link")], True),
        ("case variant", [("Workflows", "dir"),
         ("Workflows/ci.yml", "file")], True),
        ("missing ci", [("workflows", "dir")], True),
        ("missing all", [], True),
        ("duplicate", exact + [("workflows/ci.yml", "file")],
         True),
    ]
    failures = []
    for name, entries, expect in cases:
        problems = check(entries)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append("synthetic %r wrongly flagged: %s"
                            % (name, problems))
    return failures

def main():
    failures = synthetic_controls()
    entries, problems = inventory(ROOT / ".github")
    failures.extend(problems)
    if not problems:
        failures.extend(check(entries))
    for failure in failures:
        print("arch65-github-inventory-exact-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch65-github-inventory-exact-boundary-ok "
          "(%d entries, exactly workflows/ + "
          "workflows/ci.yml)" % len(entries))
    return 0


if __name__ == "__main__":
    sys.exit(main())
