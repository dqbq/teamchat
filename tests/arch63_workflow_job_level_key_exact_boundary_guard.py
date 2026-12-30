#!/usr/bin/env python3
"""arch-63: workflow job-level-key-exact boundary guard.

arch-62 made the top-level key set exact, but one level
down the sole job's own key set is only judged key by
key: arch-59 pins runs-on:, arch-60 timeout-minutes:,
arch-56 the steps: sequence, and arch-36/38/39/40/42/
43/45 ban name:/container:/environment:/strategy:/
needs:/env:/uses: at job level. An unknown or future
job-level key nobody reviewed -- services:, outputs:,
secrets:, a job concurrency:/permissions: override, or
a duplicated, missing or reordered known key whose own
guard reads first-match -- passes every exact guard
while GitHub adopts that surface inside the one job
this project trusts. Exact twin of arch-62, one level
down at the job's own key inventory.

Contract over .github/workflows/*: inside jobs:, the
job-level (indent-4) keys, in file order, are exactly
runs-on, timeout-minutes, steps, each once (quoted ok);
runs-on:/timeout-minutes: carry an inline scalar and
steps: is a bare block sequence. The job entry itself
(indent 2) is a bare block mapping; any other indent-2/4
line inside jobs: fails closed. Comments stripped
quote-aware; jobs/steps floors stop vacuous passes.
Limit: declared, not measured -- values under each key
stay their own guards' contract, a key-shaped line in a
run: block scalar fails closed, and a genuine new
job-level key names itself here, same commit. Controls
first, arch-18 cap (200 lines / 9000 bytes).
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
KEY = re.compile(r"^([ ]*)['\"]?([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")
EXACT = ["runs-on", "timeout-minutes", "steps"]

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

def check(files, min_workflows=0):
    """files: {path: text}. Returns (problems, key count)."""
    problems, total = [], 0
    if len(files) < min_workflows:
        problems.append("%d workflows, floor %d" % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        if not any(JOBS.match(l) for l in lines):
            problems.append("%s: no jobs: mapping" % path)
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        found, in_jobs, seen_job = [], False, False
        for num, line in enumerate(lines, 1):
            if not line:
                continue
            if line[0] == "\t":
                if in_jobs:
                    problems.append("%s:%d: tab inside jobs: %r"
                                    % (path, num, line))
                continue
            indent = len(line) - len(line.lstrip(" "))
            if indent == 0:
                in_jobs = bool(JOBS.match(line))
                continue
            if not in_jobs or indent not in (2, 4):
                continue
            match = KEY.match(line)
            if not match:
                problems.append("%s:%d: not a plain key: entry "
                                "inside jobs: %r" % (path, num, line))
                continue
            key, value = match.group(2), match.group(3).strip()
            if indent == 2:
                seen_job = True
                if value:
                    problems.append("%s:%d: job %s: must be a bare "
                                    "block mapping, not %r"
                                    % (path, num, key, value))
                continue
            if not seen_job:
                problems.append("%s:%d: job-level key %s: before "
                                "any job" % (path, num, key))
            found.append(key)
            if key in EXACT[:2] and not value:
                problems.append("%s:%d: %s: must carry its inline "
                                "scalar" % (path, num, key))
            if key == "steps" and value:
                problems.append("%s:%d: steps: must be a bare block "
                                "sequence, not %r" % (path, num, value))
        total += len(found)
        if found != EXACT:
            problems.append(
                "%s: job-level keys must be exactly %r in order, "
                "got %r -- no unknown, duplicated, missing or "
                "reordered key" % (path, EXACT, found))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    top = ("name: CI\npermissions:\n  contents: read\n"
           "on:\n  push:\n    branches: [main]\n"
           "concurrency:\n  group: ci\n"
           "jobs:\n  c:\n    runs-on: ubuntu-latest\n"
           "    timeout-minutes: 5\n    steps:\n"
           "      - uses: actions/checkout@v4\n"
           "        with:\n          persist-credentials: false\n"
           "      - run: sh run.sh\n")
    def wf(text):
        return {"ci.yml": text}
    cases = [
        ("exact", wf(top), False),
        ("quoted", wf(top.replace("runs-on:", "'runs-on':")
                      .replace("steps:", '"steps":')), False),
        ("comment", wf(top.replace(
            "    steps:", "    # future: x\n    steps:")), False),
        ("unknown key", wf(top.replace(
            "    steps:", "    future: x\n    steps:")), True),
        ("services", wf(top.replace(
            "    steps:", "    services:\n      db:\n"
            "        image: x\n    steps:")), True),
        ("job env", wf(top.replace(
            "    steps:", "    env:\n      A: b\n    steps:")), True),
        ("missing timeout", wf(top.replace(
            "    timeout-minutes: 5\n", "")), True),
        ("duplicate steps", wf(top + "    steps:\n"
                                "      - run: x\n"), True),
        ("reordered", wf(top.replace(
            "    runs-on: ubuntu-latest\n"
            "    timeout-minutes: 5\n",
            "    timeout-minutes: 5\n"
            "    runs-on: ubuntu-latest\n")), True),
        ("renamed", wf(top.replace("timeout-minutes:",
                                   "timeout-minute:")), True),
        ("flow steps", wf(top.replace("    steps:\n",
                                      "    steps: []\n")), True),
        ("bare runs-on", wf(top.replace(
            "    runs-on: ubuntu-latest\n", "    runs-on:\n")), True),
        ("flow job", wf(top.replace("  c:\n", "  c: {}\n")), True),
        ("second job", wf(top + "  d:\n"
                          "    runs-on: ubuntu-latest\n"
                          "    timeout-minutes: 5\n"
                          "    steps:\n      - run: x\n"), True),
        ("no jobs", wf(top.replace("jobs:\n", "jobz:\n")), True),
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
    problems, keys = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    for failure in failures:
        print("arch63-workflow-job-level-key-exact-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch63-workflow-job-level-key-exact-boundary-ok "
          "(%d workflows, %d job-level keys, exactly runs-on/"
          "timeout-minutes/steps)"
          % (len(files), keys))
    return 0


if __name__ == "__main__":
    sys.exit(main())
