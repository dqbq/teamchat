#!/usr/bin/env python3
"""arch-67: deploy/ inventory-exact boundary guard.

arch-66 made the repo root inventory exact, naming
deploy/ as one declared root directory, and arch-20
budgets the size of deploy/*.sh -- but nothing
inventories inside deploy/ itself. A committed
deploy/Dockerfile, docker-compose.yml, extra .sh,
systemd unit, .env or nested stray passes every
exact guard while deploy and hosting tools adopt
that surface beside the one supervisor this project
ships, deploy/run-service.sh. Exact twin of arch-65,
one declared root directory down.

Contract: the deploy/ tree, walked without following
symlinks, contains exactly the regular file
run-service.sh, nothing else -- no extra file,
directory, symlink or special file, at any depth,
hidden or not, case-exact. deploy/ itself must be a
real directory, not a symlink. Limit: declared, not
measured -- run-service.sh's contents and size stay
arch-20's and its own guards' contract, and a
genuine new deploy surface names itself here, same
commit. Controls first, arch-18 cap (200/9000).
"""
import os, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXACT = [("run-service.sh", "file")]

def check(entries):
    """entries: [(relpath, kind)] under deploy/, any
    order. Returns problems; inventory exactly EXACT."""
    got = sorted(entries)
    if got == sorted(EXACT):
        return []
    return ["deploy inventory must be exactly %r, got %r -- "
            "no unreviewed Dockerfile/compose/unit/env/"
            "stray surface" % (sorted(EXACT), got)]

def inventory(base):
    """Walk base (deploy/) without following symlinks.
    Returns (entries, problems)."""
    if base.is_symlink():
        return [], ["deploy is a symlink, not a directory"]
    if not base.is_dir():
        return [], ["deploy directory missing"]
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
        ("dockerfile", exact + [("Dockerfile", "file")],
         True),
        ("compose", exact + [("docker-compose.yml", "file")],
         True),
        ("extra script", exact + [("extra.sh", "file")],
         True),
        ("systemd unit", exact + [("teamchat.service",
         "file")], True),
        ("env file", exact + [(".env", "file")], True),
        ("nested stray", exact + [("sub", "dir"),
         ("sub/x.sh", "file")], True),
        ("hidden file", exact + [(".hidden", "file")], True),
        ("empty dir", exact + [("certs", "dir")], True),
        ("symlink supervisor",
         [("run-service.sh", "link")], True),
        ("supervisor as dir",
         [("run-service.sh", "dir")], True),
        ("case variant", [("Run-Service.sh", "file")], True),
        ("missing supervisor", [], True),
        ("duplicate", exact + [("run-service.sh", "file")],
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
    entries, problems = inventory(ROOT / "deploy")
    failures.extend(problems)
    if not problems:
        failures.extend(check(entries))
    for failure in failures:
        print("arch67-deploy-inventory-exact-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch67-deploy-inventory-exact-boundary-ok "
          "(%d entries, exactly run-service.sh)"
          % len(entries))
    return 0


if __name__ == "__main__":
    sys.exit(main())
