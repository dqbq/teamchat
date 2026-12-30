#!/usr/bin/env python3
"""arch-66: repo-root inventory-exact boundary guard.

arch-65 made the .github/ tree inventory exact, but
one level up the repo root itself is uninventoried:
every arch guard reads a named path (src/, tests/,
.github/workflows/ci.yml, run.sh), so a committed
root-level Makefile, Dockerfile, package.json,
.gitignore/.gitattributes, .editorconfig, LICENSE or
stray script passes every exact guard while build,
deploy and hosting tools adopt that surface beside
the one judge this project trusts (run.sh in CI).
Exact twin of arch-65, one level up at the root's
own inventory.

Contract: the repo root, listed without following
symlinks, contains exactly the directories .github/,
deploy/, docs/, include/, src/, tests/ and the
regular files README.md, run.sh, teamchat.c,
teamserver.c, case-exact, kinds exact -- plus only
the declared non-source entries .git/ (VCS metadata,
present in every checkout) and teamchat/teamserver
(the regular files run.sh lines 3-4 build before
this guard runs). No other file, directory, symlink
or special file, hidden or not. Limit: declared,
not measured -- contents below the root stay their
own guards' contract, an untracked stray in a dirty
tree fails closed here too, and a genuine new root
surface names itself here, same commit. Controls
first, arch-18 cap (200 lines / 9000 bytes).
"""
import os, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXACT = [(".github", "dir"), ("README.md", "file"),
         ("deploy", "dir"), ("docs", "dir"),
         ("include", "dir"), ("run.sh", "file"),
         ("src", "dir"), ("teamchat.c", "file"),
         ("teamserver.c", "file"), ("tests", "dir")]
OPTIONAL = [(".git", "dir"), ("teamchat", "file"),
            ("teamserver", "file")]

def check(entries):
    """entries: [(name, kind)] at the root, any order.
    Returns problems; required set exact, only the
    declared optional entries may also appear."""
    got = sorted(entries)
    rest = [e for e in got if e not in OPTIONAL]
    # An optional name with the wrong kind is not the
    # declared entry, so it stays in rest and fails.
    if rest == sorted(EXACT) and len(got) == len(set(got)):
        return []
    return ["root inventory must be exactly %r plus "
            "optional %r, got %r -- no unreviewed "
            "Makefile/Dockerfile/package.json/dotfile/"
            "stray surface" % (sorted(EXACT), OPTIONAL,
                               got)]

def inventory(base):
    """List base (repo root) without following links.
    Returns (entries, problems)."""
    if base.is_symlink() or not base.is_dir():
        return [], ["repo root is not a real directory"]
    entries = []
    try:
        children = sorted(os.scandir(base),
                          key=lambda e: e.name)
    except OSError as exc:
        return [], ["repo root unreadable: %s" % exc]
    for child in children:
        if child.is_symlink():
            kind = "link"
        elif child.is_dir(follow_symlinks=False):
            kind = "dir"
        elif child.is_file(follow_symlinks=False):
            kind = "file"
        else:
            kind = "other"
        entries.append((child.name, kind))
    return entries, []

def synthetic_controls():
    """Each negative case must be caught."""
    exact = list(EXACT)
    cases = [
        ("exact", exact, False),
        ("reversed", list(reversed(exact)), False),
        ("with optionals", exact + OPTIONAL, False),
        ("makefile", exact + [("Makefile", "file")], True),
        ("dockerfile", exact + [("Dockerfile", "file")],
         True),
        ("package.json", exact + [("package.json", "file")],
         True),
        ("gitignore", exact + [(".gitignore", "file")],
         True),
        ("hidden file", exact + [(".hidden", "file")], True),
        ("extra dir", exact + [("tools", "dir")], True),
        ("symlink run.sh",
         [(n, "link" if n == "run.sh" else k)
          for n, k in exact], True),
        ("src as file",
         [(n, "file" if n == "src" else k)
          for n, k in exact], True),
        ("case variant",
         [(n.upper() if n == "tests" else n, k)
          for n, k in exact], True),
        ("git as file", exact + [(".git", "file")], True),
        ("binary as dir", exact + [("teamchat", "dir")],
         True),
        ("missing readme",
         [e for e in exact if e[0] != "README.md"], True),
        ("missing all", [], True),
        ("duplicate", exact + [("run.sh", "file")], True),
    ]
    failures = []
    for name, entries, expect in cases:
        problems = check(entries)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append("synthetic %r wrongly flagged: "
                            "%s" % (name, problems))
    return failures

def main():
    failures = synthetic_controls()
    entries, problems = inventory(ROOT)
    failures.extend(problems)
    if not problems:
        failures.extend(check(entries))
    for failure in failures:
        print("arch66-root-inventory-exact-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch66-root-inventory-exact-boundary-ok "
          "(%d entries, exactly the declared root "
          "inventory)" % len(entries))
    return 0


if __name__ == "__main__":
    sys.exit(main())
