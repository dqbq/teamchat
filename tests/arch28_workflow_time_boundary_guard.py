#!/usr/bin/env python3
"""arch-28: workflow time-boundary guard.

arch-22..27 pinned uses: refs, token scope, checkout
credentials, triggers/secrets, script injection and WHERE
CI runs -- but nothing bounds HOW LONG it runs. A job with
no timeout-minutes inherits GitHub's 360-minute ceiling,
so a hung/hostile sh run.sh (push/PR code) can hold the
runner six hours, starving the queue and every verdict.

Contract over .github/workflows/*: every job declares
exactly one direct timeout-minutes, plain integer 1..15
(today ci.yml: 5; 15 is 3x headroom, not a second 360);
expressions, duplicates and flow-map jobs: fail, each
hides the bound from a line guard; step-level timeouts
sit in the same bound. Workflow/job floors stop vacuous
passes; a longer need names itself here, same commit.
Limit: declared, not measured. Controls first, arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS, MIN_JOBS, MAX_MINUTES = 1, 1, 15  # ci.yml, job c
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:[ ]*(.*)$")
KEY = re.compile(r"^([ ]*)(?:-[ ]+)?['\"]?([A-Za-z_][A-Za-z0-9_-]*)"
                 r"['\"]?[ ]*:[ ]*(.*)$")
TIMEOUT = re.compile(r"^([ ]*)(?:-[ ]+)?['\"]?timeout-minutes['\"]?[ ]*:[ ]*(.*)$")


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


def value_problem(path, num, raw):
    """None if raw is a plain integer bound, else why not."""
    value = raw.strip().strip("'\"")
    if "${{" in value:
        return ("%s:%d: timeout-minutes expression %r hides the "
                "time bound; name plain minutes" % (path, num, raw))
    if not re.fullmatch(r"[0-9]+", value):
        return "%s:%d: timeout-minutes %r is not a plain integer" % (path, num, raw)
    if not 1 <= int(value) <= MAX_MINUTES:
        return ("%s:%d: timeout-minutes %s outside 1..%d -- an "
                "unbounded job defaults to GitHub's 360; name any "
                "longer need in this guard, same commit"
                % (path, num, value, MAX_MINUTES))
    return None


def jobs_of(path, lines, problems):
    """[(job name, [(num, line), ...]), ...] under jobs:."""
    jobs, idx = [], 0
    while idx < len(lines) and not JOBS.match(lines[idx]):
        idx += 1
    if idx == len(lines):
        problems.append("%s: no jobs: mapping" % path)
        return jobs
    if JOBS.match(lines[idx]).group(1).strip():
        problems.append("%s:%d: flow-map jobs: hides bounds" % (path, idx + 1))
        return jobs
    idx, job_indent = idx + 1, None
    while idx < len(lines):
        line = lines[idx]
        if line.strip() and indent_of(line) == 0:
            break
        match = KEY.match(line)
        if match and line.strip() and not line.lstrip().startswith("- "):
            if job_indent is None:
                job_indent = len(match.group(1))
            if len(match.group(1)) == job_indent:
                jobs.append((match.group(2), []))
                idx += 1
                continue
        if jobs:
            jobs[-1][1].append((idx + 1, line))
        idx += 1
    return jobs


def check(files, min_workflows=0, min_jobs=0):
    """files: {path: text}. Returns (problems, job count)."""
    problems, total = [], 0
    if len(files) < min_workflows:
        problems.append("only %d workflows found (floor %d); glob or "
                        "tree collapsed" % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        for name, block in jobs_of(path, lines, problems):
            total += 1
            key_indent = next((indent_of(l) for _n, l in block
                               if l.strip()), None)
            direct = []
            for num, line in block:
                match = TIMEOUT.match(line)
                if not match:
                    continue
                problem = value_problem(path, num, match.group(2))
                if problem:
                    problems.append(problem)
                if len(match.group(1)) == key_indent and \
                        not line.lstrip().startswith("- "):
                    direct.append(num)
            if not direct:
                problems.append(
                    "%s: job %r declares no direct timeout-minutes; "
                    "it would default to GitHub's 360-minute ceiling"
                    % (path, name))
            elif len(direct) > 1:
                problems.append(
                    "%s: job %r declares timeout-minutes %d times "
                    "(lines %s); YAML last-wins hides the bound"
                    % (path, name, len(direct), direct))
    if total < min_jobs:
        problems.append("only %d jobs (floor %d)" % (total, min_jobs))
    return problems, total


def synthetic_controls():
    """Each negative case must be caught."""
    def wf(body):
        return {"ci.yml": "name: CI\non: push\njobs:\n  c:\n" + body}
    def two(a, b):
        return {"ci.yml": "jobs:\n  a:\n" + a + "  b:\n" + b}
    good = wf("    runs-on: ubuntu-latest\n"
              "    # timeout-minutes: 360 would be wrong\n"
              "    timeout-minutes: 5\n    steps:\n"
              "      - run: sh run.sh\n        timeout-minutes: 4\n")
    t = "    timeout-minutes: %s\n"
    cases = [
        ("positive", good, False), ("quoted", wf(t % "'15'"), False),
        ("two jobs", two(t % 5, t % 9), False),
        ("missing", wf("    runs-on: ubuntu-latest\n"), True),
        ("step only", wf("    steps:\n      - run: x\n"
                         "        timeout-minutes: 5\n"), True),
        ("default 360", wf(t % 360), True), ("zero", wf(t % 0), True),
        ("expression", wf(t % "${{ vars.t }}"), True),
        ("float", wf(t % "5.5"), True),
        ("duplicate", wf((t % 5) + (t % 6)), True),
        ("step over", wf((t % 5) + "    steps:\n      - run: x\n"
                         "        timeout-minutes: 60\n"), True),
        ("flow jobs", {"ci.yml": "jobs: {c: {timeout-minutes: 5}}\n"}, True),
        ("no jobs", {"ci.yml": "name: CI\non: push\n"}, True),
        ("2nd unbounded", two(t % 5, "    runs-on: ubuntu-latest\n"), True),
        ("job floor", good, True), ("workflow floor", {}, True),
    ]
    failures = []
    for name, files, expect in cases:
        problems, _ = check(files, 1 if name == "workflow floor" else 0,
                            99 if name == "job floor" else 0)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append("synthetic %r wrongly flagged: %s"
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
    problems, total = check(files, MIN_WORKFLOWS, MIN_JOBS)
    failures.extend(problems)
    if failures:
        for failure in failures:
            print("arch28-workflow-time-boundary FAIL: %s" % failure)
        return 1
    print("arch28-workflow-time-boundary-ok (%d workflows, %d jobs, "
          "timeout-minutes 1..%d)" % (len(files), total, MAX_MINUTES))
    return 0


if __name__ == "__main__":
    sys.exit(main())
