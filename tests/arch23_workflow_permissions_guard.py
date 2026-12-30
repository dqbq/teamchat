#!/usr/bin/env python3
"""arch-23: workflow GITHUB_TOKEN permissions guard.

arch-22 pinned every uses: ref, but ci.yml declared no
permissions:, so CI's token took the repository default
scope -- potentially write -- in the one judge this
project trusts. Nothing here needs write: checkout
reads, upload-artifact uses the runtime token, run.sh
only builds/tests. A compromised step should find a
read-only token, not a writable repository.

Contract over .github/workflows/*: every workflow
declares a top-level permissions: block exactly once
(absent = repo-default scope, duplicate = ambiguous);
the block is an explicit scope mapping, never inline
write-all/read-all (read-all grants every read scope,
far past contents) and never empty; every scope value,
top-level or job-level override, is read or none --
any write fails, a future write need names its scope
here in the same commit as a deliberate exception; a
workflow-count floor stops vacuous passes. Under
arch-18's 200-line/9000-byte cap; synthetic negative
controls run first.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml",
            ".github/workflows/*.yaml")

# Floor at today's 1 workflow.
MIN_WORKFLOWS = 1

PERM = re.compile(r"^([ \t]*)permissions:[ \t]*(\S.*)?$")
ENTRY = re.compile(r"^([ \t]+)([a-z][a-z-]*):[ \t]*(\S+)[ \t]*$")
ALLOWED = ("read", "none")


def check(files, min_workflows=0):
    """files: {path: text}. Returns problem strings."""
    problems = []
    if len(files) < min_workflows:
        problems.append(
            "only %d workflows found (floor %d); "
            "glob or tree collapsed"
            % (len(files), min_workflows))
    for path in sorted(files):
        problems.extend(check_one(path, files[path]))
    return problems


def check_one(path, text):
    lines = text.splitlines()
    problems = []
    top = 0
    i = 0
    while i < len(lines):
        match = PERM.match(lines[i])
        if not match:
            i += 1
            continue
        indent = len(match.group(1))
        inline = (match.group(2) or "").strip()
        if indent == 0:
            top += 1
        if inline:
            problems.append(
                "%s: permissions: %s -- inline form "
                "refused; declare an explicit scope "
                "mapping (write-all/read-all grant "
                "past need)" % (path, inline))
            i += 1
            continue
        entries, i = block_entries(lines, i + 1, indent)
        if not entries:
            problems.append(
                "%s: permissions: block is empty -- "
                "name each scope explicitly" % path)
        for scope, value in entries:
            if value not in ALLOWED:
                problems.append(
                    "%s: permissions %s: %s -- only "
                    "read/none allowed; a write scope "
                    "needs a named exception in "
                    "tests/arch23_workflow_permissions"
                    "_guard.py in this commit"
                    % (path, scope, value))
    if top == 0:
        problems.append(
            "%s: no top-level permissions: block -- "
            "token scope falls back to the repository "
            "default" % path)
    elif top > 1:
        problems.append(
            "%s: %d top-level permissions: blocks -- "
            "scope is ambiguous" % (path, top))
    return problems


def block_entries(lines, i, indent):
    """Scope entries under a permissions: line.

    Returns ([(scope, value)], next line index). The
    block ends at the first non-blank line indented
    no deeper than the permissions: line itself.
    """
    entries = []
    while i < len(lines):
        line = lines[i]
        if not line.strip() or line.lstrip().startswith("#"):
            i += 1
            continue
        stripped = len(line) - len(line.lstrip(" \t"))
        if stripped <= indent:
            break
        match = ENTRY.match(line)
        if match:
            entries.append((match.group(2),
                            match.group(3).strip("'\"")))
        else:
            entries.append(("<malformed>", line.strip()))
        i += 1
    return entries, i


def synthetic_controls():
    """Each negative case must be caught."""
    good = {"ci.yml": "name: CI\npermissions:\n"
            "  contents: read\njobs:\n  c:\n"
            "    permissions:\n      contents: none\n"}
    cases = [
        ("positive", good, False),
        ("missing block",
         {"ci.yml": "name: CI\njobs:\n"}, True),
        ("write-all",
         {"ci.yml": "permissions: write-all\n"}, True),
        ("read-all",
         {"ci.yml": "permissions: read-all\n"}, True),
        ("empty mapping inline",
         {"ci.yml": "permissions: {}\n"}, True),
        ("empty block",
         {"ci.yml": "permissions:\njobs:\n"}, True),
        ("contents write",
         {"ci.yml": "permissions:\n"
                     "  contents: write\n"}, True),
        ("job-level write override",
         {"ci.yml": "permissions:\n  contents: read\n"
                     "jobs:\n  c:\n    permissions:\n"
                     "      issues: write\n"}, True),
        ("duplicate top-level",
         {"ci.yml": "permissions:\n  contents: read\n"
                     "permissions:\n  contents: read\n"},
         True),
        ("unknown value",
         {"ci.yml": "permissions:\n"
                     "  contents: admin\n"}, True),
        ("workflow floor", good, True),  # floor raised
    ]
    failures = []
    for name, files, expect in cases:
        floor = 99 if name == "workflow floor" else 0
        problems = check(files, floor)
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
                    path.read_text(errors="ignore")
    failures.extend(check(files, MIN_WORKFLOWS))
    if failures:
        for failure in failures:
            print("arch23-workflow-permissions FAIL: %s"
                  % failure)
        return 1
    print("arch23-workflow-permissions-ok "
          "(%d workflows, read-only token scope)"
          % len(files))
    return 0


if __name__ == "__main__":
    sys.exit(main())
