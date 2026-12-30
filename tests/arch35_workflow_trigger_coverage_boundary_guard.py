#!/usr/bin/env python3
"""arch-35: workflow trigger-coverage boundary guard.

arch-22..34 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets, injection,
runner, time, failure masking, if: skipping, env-file
state, artifacts and concurrency -- but nothing pins WHICH
changes CI judges. ci.yml triggers on push to main
(paths-ignore only docs/** and *.md) and on every
pull_request. Widen paths-ignore to src/**, drop
pull_request, narrow branches, or add schedule/
workflow_dispatch/workflow_run and CI either never judges
code (green by absence, arch-30's skip one level up) or
runs outside the push/PR boundary arch-25..34 assumed: a
trigger-coverage boundary, distinct from arch-25's
privileged pull_request_target/secrets ban.

Contract over .github/workflows/*: exactly one top-level
on: block mapping, keys exactly push then pull_request;
push keys exactly branches: [main] then paths-ignore:
['docs/**', '*.md'] (only prose may skip CI);
pull_request bare (no branch/type filter narrows it); no
flow/scalar on:, no other trigger. Comments stripped
quote-aware; jobs/steps floors stop vacuous passes.
Limit: declared, not measured; a genuine new trigger
names itself here, same commit. Controls first, arch-18 cap."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
KEY = re.compile(r"^([ ]*)['\"]?([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")
PUSH = [("branches", "[main]"), ("paths-ignore", "['docs/**', '*.md']")]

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

def norm(value):
    """Drop blanks/quote style: [main] == ['main'] == [ "main" ]."""
    return re.sub(r"[\s'\"]", "", value)

def child_keys(block, depth):
    """[key, value, nested] for keys at exactly depth indent;
    deeper lines belong to the last key."""
    out = []
    for line in block:
        if not line.strip():
            continue
        match = KEY.match(line)
        if match and len(match.group(1)) == depth:
            out.append([match.group(2), match.group(3), []])
        elif out:
            out[-1][2].append(line)
        else:
            out.append([None, line.strip(), []])
    return out

def check_on(path, num, value, block):
    if value.strip():
        return ["%s:%d: on: must be a block mapping, not %r"
                % (path, num, value.strip())]
    keys = child_keys(block, 2)
    if [k[0] for k in keys] != ["push", "pull_request"]:
        return ["%s:%d: triggers must be exactly push then "
                "pull_request, got %r -- code changes and PRs "
                "are judged, nothing else triggers CI"
                % (path, num, [k[0] for k in keys])]
    problems, (push, pr) = [], keys
    if push[1].strip():
        problems.append("%s:%d: push: must be a block mapping, "
                        "not %r" % (path, num, push[1]))
    got = [(k[0], norm(k[1])) for k in child_keys(push[2], 4)]
    if got != [(k, norm(v)) for k, v in PUSH]:
        problems.append("%s:%d: push: must be exactly branches: "
                        "[main] + paths-ignore: ['docs/**', "
                        "'*.md'], got %r -- only prose may skip CI"
                        % (path, num, got))
    if pr[1].strip() or any(l.strip() for l in pr[2]):
        problems.append("%s:%d: pull_request: must be bare (no "
                        "branch/type filter narrows it)" % (path, num))
    return problems

def check(files, min_workflows=0):
    """files: {path: text}. Returns (problems, count)."""
    problems, total = [], 0
    if len(files) < min_workflows:
        problems.append("%d workflows, floor %d"
                        % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        if not any(JOBS.match(l) for l in lines):
            problems.append("%s: no jobs: mapping" % path)
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        found = 0
        for num, line in enumerate(lines, 1):
            match = KEY.match(line)
            if not match or match.group(2) != "on":
                continue
            if len(match.group(1)) != 0:
                problems.append("%s:%d: on: only at workflow level"
                                % (path, num))
                continue
            found += 1
            block = []
            for sub in lines[num:]:
                if sub.strip() and not sub.startswith(" "):
                    break
                block.append(sub)
            problems.extend(check_on(path, num, match.group(3), block))
        total += found
        if found != 1:
            problems.append("%s: exactly one top-level on:, got %d"
                            % (path, found))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    on = ("on:\n  push:\n    branches: [main]\n"
          "    paths-ignore: ['docs/**', '*.md']\n  pull_request:\n")
    def wf(body):
        return {"ci.yml": body + "jobs:\n  c:\n    steps:\n"
                "      - run: sh run.sh\n"}
    pr = "  pull_request:\n"
    cases = [
        ("exact", wf(on), False),
        ("comment", wf("# on: push only\n" + on), False),
        ("quoted", wf(on.replace("[main]", "['main']")
                      .replace("'docs/**'", '"docs/**"')), False),
        ("missing", wf(""), True), ("duplicate", wf(on + on), True),
        ("flow", wf("on: [push, pull_request]\n"), True),
        ("scalar", wf("on: push\n"), True),
        ("no pr", wf(on.replace(pr, "")), True),
        ("no push", wf("on:\n" + pr), True),
        ("schedule", wf(on.replace(pr, "  schedule:\n"
                                   "    - cron: '0 0 * * *'\n" + pr)), True),
        ("dispatch", wf(on + "  workflow_dispatch:\n"), True),
        ("ignore src", wf(on.replace("'docs/**'", "'src/**'")), True),
        ("ignore tests", wf(on.replace("'*.md'", "'tests/**'")), True),
        ("no paths-ignore", wf(on.replace(
            "    paths-ignore: ['docs/**', '*.md']\n", "")), True),
        ("branch widened", wf(on.replace("[main]", "[main, dev]")), True),
        ("branch other", wf(on.replace("[main]", "[dev]")), True),
        ("pr filtered", wf(on.replace(pr, pr + "    branches: [main]\n")), True),
        ("pr types", wf(on.replace(pr, pr + "    types: [opened]\n")), True),
        ("push extra key", wf(on.replace(pr, "    tags: ['v*']\n" + pr)), True),
        ("swapped", wf("on:\n" + pr + "  push:\n    branches: [main]\n"
                       "    paths-ignore: ['docs/**', '*.md']\n"), True),
        ("no jobs", {"ci.yml": on}, True), ("floor", {}, True),
    ]
    failures = []
    for name, files, expect in cases:
        problems, _ = check(files, 1 if name == "floor" else 0)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append("synthetic %r wrongly flagged: %s"
                            % (name, problems))
    return failures

def main():
    failures = synthetic_controls()
    files = {p.relative_to(ROOT).as_posix(): p.read_text(errors="ignore")
             for pat in PATTERNS for p in sorted(ROOT.glob(pat))
             if p.is_file()}
    problems, found = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    for failure in failures:
        print("arch35-workflow-trigger-coverage-boundary FAIL: %s" % failure)
    if failures:
        return 1
    print("arch35-workflow-trigger-coverage-boundary-ok "
          "(%d workflows, %d on:, push-main + PR only)" % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
