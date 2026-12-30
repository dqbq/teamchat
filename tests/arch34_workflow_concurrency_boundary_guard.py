#!/usr/bin/env python3
"""arch-34: workflow concurrency boundary guard.

arch-22..33 pinned uses: refs, token scope, checkout
credentials and source, triggers/secrets, injection,
WHERE CI runs, HOW LONG, failure masking, if: skipping,
cross-step env state and artifact ingress/egress -- but
nothing pins WHICH run of a ref is the judge. Without
concurrency, overlapping runs for one ref race and a
stale run can finish green after a newer push, so its
verdict is read for a commit it never judged; a group
without github.ref instead cancels unrelated refs
against each other, and cancel-in-progress: false (or
queueing) lets the stale run complete anyway. That is
a run-identity boundary, distinct from arch-28's time
bound and arch-30's condition skipping: every run is
honest, but only the latest per ref may stand.

Contract over .github/workflows/*: exactly one
workflow-level concurrency: mapping per workflow, no
job/step-level concurrency, its keys exactly
group: ci-${{ github.ref }} then
cancel-in-progress: true, no queue: or other key, no
flow/scalar form. Comments stripped; jobs/steps floors
stop vacuous passes. Limit: declared, not measured --
GitHub's cancellation timing stays CI/review's job; a
genuine queueing need names itself here, same commit.
Controls first, under the arch-18 cap."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
KEY = re.compile(r"^([ ]*)['\"]?([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")
EXACT = [("group", "ci-${{ github.ref }}"), ("cancel-in-progress", "true")]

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

def indent_of(line):
    return len(line) - len(line.lstrip(" "))

def unquote(value):
    value = value.strip()
    if len(value) >= 2 and value[0] == value[-1] \
            and value[0] in "'\"":
        return value[1:-1]
    return value

def check_block(path, num, value, block):
    """value: inline after concurrency: (must be empty);
    block: lines deeper than it. Keys, in order, must be
    exactly EXACT -- any other group cancels the wrong
    runs, any missing/false cancel lets a stale run
    stand, and any extra key reshapes queueing."""
    if value.strip():
        return ["%s:%d: concurrency must be a block mapping, "
                "not %r" % (path, num, value.strip())]
    keys = []
    for line in block:
        if not line.strip():
            continue
        match = KEY.match(line)
        if not match:
            return ["%s:%d: unparsed line in concurrency "
                    "block: %r" % (path, num, line.strip())]
        key, val = match.group(2), unquote(match.group(3))
        keys.append((key, val.lower()
                     if key == "cancel-in-progress" else val))
    if keys != EXACT:
        return ["%s:%d: concurrency must be exactly group: "
                "ci-${{ github.ref }} + cancel-in-progress: "
                "true, got %r -- latest run per ref only"
                % (path, num, keys)]
    return []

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
            if not match or match.group(2) != "concurrency":
                continue
            if len(match.group(1)) != 0:
                problems.append("%s:%d: concurrency only at "
                                "workflow level" % (path, num))
                continue
            found += 1
            block = []
            for sub in lines[num:]:
                if sub.strip() and indent_of(sub) == 0:
                    break
                block.append(sub)
            problems.extend(check_block(path, num,
                                        match.group(3), block))
        total += found
        if found != 1:
            problems.append("%s: exactly one workflow-level "
                            "concurrency, got %d" % (path, found))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    cc = ("concurrency:\n  group: ci-${{ github.ref }}\n"
          "  cancel-in-progress: true\n")
    def wf(body):
        return {"ci.yml": body + "jobs:\n  c:\n    steps:\n"
                "      - run: sh run.sh\n"}
    cases = [
        ("exact", wf(cc), False),
        ("comment", wf("# concurrency: latest only\n" + cc),
         False),
        ("quoted", wf(cc.replace("ci-${{ github.ref }}",
                                 "'ci-${{ github.ref }}'")
                      .replace("true", "'true'")), False),
        ("missing", wf(""), True),
        ("duplicate", wf(cc + cc), True),
        ("flow", wf("concurrency: {group: ci, "
                    "cancel-in-progress: true}\n"), True),
        ("scalar", wf("concurrency: ci\n"), True),
        ("no group", wf(cc.replace(
            "  group: ci-${{ github.ref }}\n", "")), True),
        ("group no ref", wf(cc.replace(
            "ci-${{ github.ref }}", "ci")), True),
        ("group workflow", wf(cc.replace(
            "github.ref", "github.workflow")), True),
        ("no cancel", wf(cc.replace(
            "  cancel-in-progress: true\n", "")), True),
        ("cancel false", wf(cc.replace("true", "false")),
         True),
        ("queue", wf(cc + "  queue: max\n"), True),
        ("swapped", wf("concurrency:\n"
                       "  cancel-in-progress: true\n"
                       "  group: ci-${{ github.ref }}\n"),
         True),
        ("job level", {"ci.yml": cc + "jobs:\n  c:\n"
                       "    concurrency:\n      group: x\n"
                       "    steps:\n"
                       "      - run: sh run.sh\n"}, True),
        ("no jobs", {"ci.yml": "name: CI\n"}, True),
        ("floor", {}, True),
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
        print("arch34-workflow-concurrency-boundary FAIL: %s"
              % failure)
    if failures:
        return 1
    print("arch34-workflow-concurrency-boundary-ok "
          "(%d workflows, %d concurrency, latest per ref)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
