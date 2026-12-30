#!/usr/bin/env python3
"""arch-22: workflow action pin guard.

arch-11..21 pin include graph, layer direction, link
closure and the size of every tracked file set, but
nothing pins what CI itself runs. .github/workflows/
ci.yml uses actions/checkout@v4 and actions/upload-
artifact@v4: floating major tags. A future uses: @main,
@master, or with no @ref at all would pass every guard
green while letting mutable third-party code into the
one judge this project trusts (CI-only verification).

Contract, machine-checked over .github/workflows/*:

* every uses: value is pinned to a version tag
  vN[.N[.N]] or a full 40-hex commit SHA -- branch
  refs, missing refs and partial refs fail;
* docker:// actions must carry an @sha256: digest;
* local ./ actions are allowed by name: they are
  versioned with this commit, so they cannot drift;
* floors on workflow/action counts, so a collapsed
  glob or a deleted workflow cannot pass vacuously.

Limit, named: a vN tag is still mutable upstream, so
this ratchets at the version-tag floor and never
loosens; full SHA pinning is a future named step
(it needs SHAs verified against upstream, which a
CI-only push cannot do from inside the workflow).
This guard stays under arch-18's 200-line/9000-byte
test cap. Synthetic negative controls run first, so
a broken parser cannot pass vacuously.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml",
            ".github/workflows/*.yaml")

# Floors at today's 1 workflow / 2 actions.
MIN_WORKFLOWS = 1
MIN_ACTIONS = 2

USES = re.compile(r"^[ \t]*-?[ \t]*uses:[ \t]*(\S+)",
                  re.M)
VERSION = re.compile(r"^v\d+(\.\d+){0,2}$")
SHA = re.compile(r"^[0-9a-f]{40}$")
DIGEST = re.compile(r"@sha256:[0-9a-f]{64}$")


def uses_values(text):
    """uses: values in order, quotes stripped."""
    return [v.strip("'\"") for v in USES.findall(text)]


def check(files, min_workflows=0, min_actions=0):
    """files: {path: text}. Returns problem strings."""
    problems = []
    if len(files) < min_workflows:
        problems.append(
            "only %d workflows found (floor %d); "
            "glob or tree collapsed"
            % (len(files), min_workflows))
    actions = 0
    for path in sorted(files):
        for value in uses_values(files[path]):
            actions += 1
            problem = pin_problem(value)
            if problem:
                problems.append("%s: uses: %s -- %s"
                                % (path, value, problem))
    if actions < min_actions:
        problems.append(
            "only %d uses: actions found (floor %d); "
            "parser or workflow collapsed"
            % (actions, min_actions))
    return problems


def pin_problem(value):
    """Why this uses: value is unpinned, or None."""
    if value.startswith(("./", "../")):
        return None  # in-repo: pinned by this commit
    if value.startswith("docker://"):
        if not DIGEST.search(value):
            return ("docker action without @sha256: "
                    "digest is a mutable image")
        return None
    if "@" not in value:
        return "no @ref: unpinned action"
    target, ref = value.rsplit("@", 1)
    if "/" not in target:
        return "not an owner/repo action path"
    if VERSION.match(ref) or SHA.match(ref):
        return None
    return ("ref %r is not a vN[.N[.N]] version tag "
            "or 40-hex SHA (branch refs drift)" % ref)


def synthetic_controls():
    """Each negative case must be caught."""
    sha = "a" * 40
    good = {"ci.yml": "steps:\n"
            "  - uses: actions/checkout@v4\n"
            "  - uses: actions/upload-artifact@v4.6.2\n"
            "  - uses: owner/repo/path@%s\n" % sha +
            "  - uses: ./.github/actions/local\n"}
    cases = [
        ("positive", good, False),
        ("branch ref @main",
         {"ci.yml": "- uses: actions/checkout@main\n"},
         True),
        ("branch ref @master",
         {"ci.yml": "- uses: actions/checkout@master\n"},
         True),
        ("missing ref",
         {"ci.yml": "- uses: actions/checkout\n"}, True),
        ("partial version @v",
         {"ci.yml": "- uses: actions/checkout@v\n"}, True),
        ("short sha",
         {"ci.yml": "- uses: actions/checkout@abc123\n"},
         True),
        ("docker without digest",
         {"ci.yml": "- uses: docker://alpine:3.19\n"},
         True),
        ("no owner/repo slash",
         {"ci.yml": "- uses: checkout@v4\n"}, True),
        ("workflow floor", good, True),  # floor raised
    ]
    failures = []
    for name, files, expect in cases:
        floor = 99 if name == "workflow floor" else 0
        problems = check(files, floor, 0)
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
    failures.extend(check(files, MIN_WORKFLOWS,
                          MIN_ACTIONS))
    if failures:
        for failure in failures:
            print("arch22-workflow-pin FAIL: %s" % failure)
        return 1
    total = sum(len(uses_values(t)) for t in files.values())
    print("arch22-workflow-pin-ok (%d workflows, "
          "%d actions pinned)" % (len(files), total))
    return 0


if __name__ == "__main__":
    sys.exit(main())
