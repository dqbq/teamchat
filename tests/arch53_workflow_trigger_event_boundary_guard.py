#!/usr/bin/env python3
"""arch-53: workflow trigger/event-name boundary guard.

arch-52 pinned key spelling, but a canonical key can
still name a trigger GitHub does not have: pus:,
pull-request: (hyphen for underscore) or Push: under
on: parses clean, every lowercase regex guard stays
green, and the workflow simply never fires -- or
fires on nothing the guards judged. The scalar and
flow spellings hide the same way: on: push,
on: [push] and on: {push: null} are legal YAML and
legal GitHub, yet no block-mapping guard ever sees
an event name to judge, so a typo inside them is
invisible. Judged trigger set and executed trigger
set diverge, silently.

Contract over .github/workflows/*: exactly one
top-level on:, written as a block mapping (on: alone
at column zero, no scalar/flow value), whose child
keys at indent two are each a known GitHub event
name, spelled canonically, at least one, no
duplicate event. A genuine new GitHub event names
itself in EVENTS here, same commit. Today ci.yml
declares push + pull_request. Event configuration
(branches, paths-ignore, types, cron), values,
block-scalar data, comments and expressions stay
legal and unjudged -- what an event declares stays
with the earlier guards. Workflow and step floors
stop vacuous passes. Controls first, arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
KEY = re.compile(r"^( *)(- )?('[^']*'|\"(?:[^\"\\]|\\.)*\""
                 r"|[^\s:#\[\]{},]+):(?: +(.*))?$")
BLOCK = re.compile(r"^[|>][+-]?[0-9]?$")
EVENTS = {
    "branch_protection_rule", "check_run", "check_suite",
    "create", "delete", "deployment", "deployment_status",
    "discussion", "discussion_comment", "fork", "gollum",
    "issue_comment", "issues", "label", "merge_group",
    "milestone", "page_build", "project", "project_card",
    "project_column", "public", "pull_request",
    "pull_request_review", "pull_request_review_comment",
    "pull_request_target", "push", "registry_package",
    "release", "repository_dispatch", "schedule", "status",
    "watch", "workflow_call", "workflow_dispatch",
    "workflow_run",
}

def strip_comment(line):
    quote = ""
    for i, ch in enumerate(line):
        if quote:
            quote = "" if ch == quote else quote
        elif ch in "'\"":
            quote = ch
        elif ch == "#" and i and line[i - 1] in " \t":
            return line[:i].rstrip()
    return line

def check(files):
    """files: {path: text}. Returns (problems, events)."""
    problems, total = [], 0
    if not files:
        problems.append("no workflow files -- the trigger "
                        "boundary is pinned over nothing")
    for path in sorted(files):
        lines = files[path].splitlines()
        if not any(STEP.match(line) for line in lines):
            problems.append("%s: no uses:/run: step" % path)
        seen_on, events, in_on = 0, [], False
        block_indent = None
        for number, raw in enumerate(lines, 1):
            line = strip_comment(raw)
            if not line.strip(): continue
            indent = len(line) - len(line.lstrip(" "))
            if block_indent is not None:
                if indent > block_indent: continue
                block_indent = None
            match = KEY.match(line)
            if indent == 0:
                in_on = bool(match and match.group(3) == "on"
                             and not match.group(2))
                if in_on:
                    seen_on += 1
                    if match.group(4):
                        problems.append(
                            "%s:%d: on: carries a scalar/flow "
                            "value %r; write the block mapping "
                            "so every event name is judged"
                            % (path, number, match.group(4)))
            elif in_on and indent == 2 and match \
                    and not match.group(2):
                name = match.group(3)
                events.append(name)
                if name not in EVENTS:
                    problems.append(
                        "%s:%d: unknown trigger event %r; "
                        "GitHub fires on nothing by that "
                        "name -- fix the spelling or name "
                        "the new event here, same commit"
                        % (path, number, name))
            if match and match.group(4) \
                    and BLOCK.match(match.group(4)):
                block_indent = indent + (2 if match.group(2)
                                         else 0)
        if seen_on != 1:
            problems.append("%s: %d top-level on: blocks, "
                            "exactly one required"
                            % (path, seen_on))
        if seen_on and not events:
            problems.append("%s: on: declares no block "
                            "event" % path)
        if len(events) != len(set(events)):
            problems.append("%s: duplicate trigger event "
                            "in %r" % (path, events))
        total += len(events)
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\non:\n  push:\n"
            "    branches: [main]\n  pull_request:\n"
            "jobs:\n  c:\n    runs-on: ubuntu-latest\n"
            "    steps:\n      - run: echo hi\n")
    def wf(body): return {".github/workflows/ci.yml": body}
    cases = [
        ("exact", wf(good), False),
        ("schedule cron", wf(good.replace(
            "pull_request:", "schedule:\n"
            "    - cron: '0 0 * * *'")), False),
        ("comment event", wf("#  pus:\n" + good), False),
        ("block data", wf(good + "x: |\n  on:\n"
                          "    pus:\n"), False),
        ("scalar on", wf(good.replace(
            "on:\n  push:\n    branches: [main]\n"
            "  pull_request:\n", "on: push\n")), True),
        ("flow seq on", wf(good.replace(
            "on:\n  push:\n    branches: [main]\n"
            "  pull_request:\n",
            "on: [push, pull_request]\n")), True),
        ("flow map on", wf(good.replace(
            "on:\n  push:\n    branches: [main]\n"
            "  pull_request:\n", "on: {pus: null}\n")), True),
        ("typo event", wf(good.replace(
            "  push:", "  pus:")), True),
        ("hyphen event", wf(good.replace(
            "pull_request:", "pull-request:")), True),
        ("case event", wf(good.replace(
            "  push:", "  Push:")), True),
        ("quoted event", wf(good.replace(
            "  push:", "  'push':")), True),
        ("duplicate event", wf(good.replace(
            "pull_request:", "push:")), True),
        ("missing on", wf(good.replace(
            "on:\n  push:\n    branches: [main]\n"
            "  pull_request:\n", "")), True),
        ("empty on", wf(good.replace(
            "  push:\n    branches: [main]\n"
            "  pull_request:\n", "")), True),
        ("second on", wf(good + "on:\n  release:\n"),
         True),
        ("no steps", wf("name: CI\non:\n  push:\n"),
         True),
        ("empty set", {}, True),
    ]
    failures = []
    for name, files, expect in cases:
        problems, _ = check(files)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append("synthetic %r wrongly flagged: %s"
                            % (name, problems))
    return failures

def main():
    failures = synthetic_controls()
    files = {p.relative_to(ROOT).as_posix(): p.read_text(errors="ignore")
             for pat in PATTERNS
             for p in sorted(ROOT.glob(pat)) if p.is_file()}
    problems, events = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch53-workflow-trigger-event-boundary FAIL: %s"
              % failure)
    if failures: return 1
    print("arch53-workflow-trigger-event-boundary-ok "
          "(%d workflow, %d trigger events judged, every "
          "event a known canonical name)"
          % (len(files), events))
    return 0

if __name__ == "__main__":
    sys.exit(main())
