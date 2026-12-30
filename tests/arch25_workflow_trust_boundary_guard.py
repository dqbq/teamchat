#!/usr/bin/env python3
"""arch-25: workflow trust-boundary guard.

arch-22 pinned uses: refs, arch-23 scoped the token to
contents: read, arch-24 stopped checkout persisting it --
but nothing stops a workflow edit reopening the boundary:
pull_request_target runs in the privileged base-repo
context (classic pwn-request once PR code is checked out,
and here sh run.sh executes that code), secrets.* hands CI
a credential it does not need (contents: read +
upload-artifact is the whole job), and secrets: inherit
forwards every secret to a reusable workflow.

Contract over .github/workflows/*: no pull_request_target
trigger (block/flow/quoted), no secrets context reference
(dot or bracket), no inherit. Comments are stripped
quote-aware, so documenting the ban stays legal while a
quoted run: string still counts. Workflow/trigger floors
stop vacuous passes; a future need names itself here in
the same commit. Limit: flow-map nested keys count as
trigger tokens (floor only; the ban is unaffected, and a
nested pull_request_target key would fail strict).
Synthetic controls run first, under arch-18's cap.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS, MIN_TRIGGERS = 1, 2  # today: ci.yml, push+pull_request
ON_KEY = re.compile(r"^(?:on|'on'|\"on\"|true):[ ]*(.*)$")
KEY = re.compile(r"^(?:-[ ]+)?['\"]?([A-Za-z_][A-Za-z0-9_-]*)['\"]?[ ]*:")
SECRETS = re.compile(r"\bsecrets[ ]*(?:\.[ ]*[A-Za-z_][A-Za-z0-9_-]*|\[)",
                     re.IGNORECASE)
INHERIT = re.compile(r"^[ ]*secrets:[ ]*inherit[ ]*$", re.IGNORECASE)
FORBIDDEN = "pull_request_target"


def indent_of(line):
    return len(line) - len(line.lstrip(" "))


def strip_comment(line):
    """Drop a YAML comment (# at start/after blanks, outside
    quotes); a # inside a quoted scalar is data."""
    quote, i = None, 0
    while i < len(line):
        ch = line[i]
        if quote:
            if quote == '"' and ch == "\\":
                i += 1
            elif ch == quote:
                quote = None
        elif ch in "'\"":
            quote = ch
        elif ch == "#" and (i == 0 or line[i - 1] in " \t"):
            return line[:i].rstrip()
        i += 1
    return line.rstrip()


def inline_triggers(value):
    """Trigger names from a one-logical-line on: value:
    scalar, flow sequence [push, ..] or flow map {push: ..}."""
    value = value.strip()
    if value[:1] in "[{" and value[-1:] in "]}":
        return re.findall(r"[A-Za-z_][A-Za-z0-9_-]*", value)
    return [value.strip("'\"")] if value else []


def triggers_of(lines):
    """All trigger names from top-level on: keys."""
    triggers = []
    for idx, line in enumerate(lines):
        match = ON_KEY.match(line) if not indent_of(line) else None
        if not match:
            continue
        value, nxt = match.group(1).strip(), idx + 1
        if value:
            while (value[:1] in "[{" and nxt < len(lines)
                   and value.count("[") + value.count("{")
                   > value.count("]") + value.count("}")):
                value += " " + lines[nxt].strip()
                nxt += 1
            triggers.extend(inline_triggers(value))
        else:
            block = []
            for rest in lines[idx + 1:]:
                if rest.strip() and not indent_of(rest):
                    break
                if rest.strip():
                    block.append(rest)
            if block:
                top = min(indent_of(b) for b in block)
                for entry in block:
                    key = KEY.match(entry.strip())
                    if indent_of(entry) == top and key:
                        triggers.append(key.group(1))
    return triggers


def check(files, min_workflows=0, min_triggers=0):
    """files: {path: text}. Returns (problems, trigger count)."""
    problems, total = [], 0
    if len(files) < min_workflows:
        problems.append("only %d workflows found (floor %d); glob or "
                        "tree collapsed" % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        found = triggers_of(lines)
        total += len(found)
        if FORBIDDEN in found:
            problems.append("%s: pull_request_target trigger -- privileged "
                            "base-repo context while sh run.sh executes "
                            "checked-out code; name any exception in this "
                            "guard, same commit" % path)
        for num, line in enumerate(lines, 1):
            if SECRETS.search(line):
                problems.append("%s:%d: secrets context reference -- CI "
                                "needs no secret (contents: read + "
                                "upload-artifact only)" % (path, num))
            if INHERIT.match(line):
                problems.append("%s:%d: secrets: inherit forwards every "
                                "secret to a reusable workflow" % (path, num))
    if total < min_triggers:
        problems.append("only %d triggers found (floor %d); parser "
                        "collapsed" % (total, min_triggers))
    return problems, total


def synthetic_controls():
    """Each negative case must be caught."""
    def wf(body):
        return {"ci.yml": "name: CI\n" + body}
    good = wf("on:\n  push:\n  pull_request:\njobs:\n  c:\n    steps:\n"
              "      # never pull_request_target or secrets.FOO\n"
              "      - run: echo ${{ github.ref }} # secrets.BAR ok\n")
    cases = [
        ("positive", good, False),
        ("flow sequence", wf("on: [push, pull_request]\n"), False),
        ("flow map", wf("on: {push: {branches: [main]}, pull_request: {}}\n"),
         False),
        ("block prt", wf("on:\n  pull_request_target:\n"), True),
        ("flow prt", wf("on: [push, pull_request_target]\n"), True),
        ("flow-map prt", wf("on: {pull_request_target: {types: [opened]}}\n"),
         True),
        ("quoted on+trigger", wf("'on':\n  'pull_request_target':\n"), True),
        ("secrets dot", wf("on: push\nenv:\n  X: ${{ secrets.FOO }}\n"), True),
        ("secrets bracket", wf("on: push\nenv:\n  X: ${{ secrets['FOO'] }}\n"),
         True),
        ("secrets inherit", wf("on: push\njobs:\n  x:\n    uses: "
         "./.github/workflows/x.yml\n    secrets: inherit\n"), True),
        ("secrets quoted run", wf("on: push\njobs:\n  c:\n    steps:\n"
         "      - run: echo \"${{ secrets.FOO }}\"\n"), True),
        ("trigger floor", good, True),   # floor raised below
        ("workflow floor", {}, True),    # floor raised below
    ]
    failures = []
    for name, files, expect in cases:
        problems, _ = check(files, 1 if name == "workflow floor" else 0,
                            99 if name == "trigger floor" else 0)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append("synthetic %r wrongly flagged: %s" % (name, problems))
    return failures


def main():
    failures = synthetic_controls()
    files = {}
    for pattern in PATTERNS:
        for path in sorted(ROOT.glob(pattern)):
            if path.is_file():
                files[path.relative_to(ROOT).as_posix()] = \
                    path.read_text(errors="ignore")
    problems, total = check(files, MIN_WORKFLOWS, MIN_TRIGGERS)
    failures.extend(problems)
    if failures:
        for failure in failures:
            print("arch25-workflow-trust-boundary FAIL: %s" % failure)
        return 1
    print("arch25-workflow-trust-boundary-ok (%d workflows, %d triggers,"
          " no privileged trigger or secret)" % (len(files), total))
    return 0


if __name__ == "__main__":
    sys.exit(main())
