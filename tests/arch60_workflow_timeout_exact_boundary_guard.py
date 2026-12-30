#!/usr/bin/env python3
"""arch-60: workflow timeout-exact boundary guard.

arch-59 made the runner exact, but the job timeout is
only bounded, not exact: arch-28 allows any plain
timeout-minutes in 1..15. So timeout-minutes: 15 (or 1)
passes every guard while tripling (or starving) the
judged run's time budget with no reviewed reason: a hung
run.sh holds the runner 3x longer, or a tightened bound
kills a healthy run as a phantom red. Exact twin of
arch-58/59, one level down at how long the judge runs.

Contract over .github/workflows/*: exactly one
timeout-minutes: key per workflow, at job level (indent
four, no dash), a plain scalar exactly 5 (quoted ok).
Flow, expression, anchored, duplicate and top/step-level
forms count and fail unless exact. Comments stripped
quote-aware; jobs/steps floors stop vacuous passes.
Limit: declared, not measured -- a key-shaped line
inside a run: block scalar fails closed, and actual
duration stays the runner's side; a genuine timeout
change names itself here, same commit. Controls first,
arch-18 cap (200 lines / 9000 bytes).
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
TIMEOUT = re.compile(r"^([ ]*)(-[ ]+)?['\"]?timeout-minutes"
                     r"['\"]?[ ]*:[ ]*(.*)$")
FLOW = re.compile(r"[{,][ ]*['\"]?timeout-minutes['\"]?[ ]*:")
EXACT = "5"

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
        problems.append("%d workflows, floor %d"
                        % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        if not any(JOBS.match(l) for l in lines):
            problems.append("%s: no jobs: mapping" % path)
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        found = []
        for num, line in enumerate(lines, 1):
            match = TIMEOUT.match(line)
            if match:
                found.append((num, match))
            elif FLOW.search(line):
                problems.append("%s:%d: flow timeout-minutes: "
                                "is not the exact scalar"
                                % (path, num))
        total += len(found)
        if len(found) != 1:
            problems.append("%s: exactly one timeout-minutes: "
                            "key, got %d" % (path, len(found)))
            continue
        num, match = found[0]
        value = match.group(3).strip().strip("'\"")
        if len(match.group(1)) != 4 or match.group(2):
            problems.append("%s:%d: timeout-minutes: must be "
                            "job-level (indent four, no dash), "
                            "not top, step or nested level"
                            % (path, num))
        elif value != EXACT:
            problems.append("%s:%d: timeout-minutes: must be "
                            "exactly %r, got %r -- no other "
                            "bound, expression or anchor the "
                            "reviewed 5-minute budget never "
                            "assumed" % (path, num, EXACT,
                                         match.group(3).strip()))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    def wf(timeout):
        return {"ci.yml": "name: CI\njobs:\n  c:\n" + timeout +
                "    steps:\n      - run: sh run.sh\n"}
    good = "    timeout-minutes: 5\n"
    cases = [
        ("exact", wf(good), False),
        ("quoted", wf("    'timeout-minutes': '5'\n"), False),
        ("comment", wf("    # timeout-minutes: 15\n" + good),
         False),
        ("missing", wf(""), True),
        ("duplicate", wf(good + good), True),
        ("arch28 ceiling", wf(good.replace("5", "15")), True),
        ("starved", wf(good.replace("5", "1")), True),
        ("zero", wf(good.replace("5", "0")), True),
        ("float", wf(good.replace("5", "5.0")), True),
        ("expression", wf("    timeout-minutes: "
                          "${{ vars.t }}\n"), True),
        ("anchored", wf("    timeout-minutes: &t 5\n"), True),
        ("empty", wf("    timeout-minutes:\n"), True),
        ("top-level", {"ci.yml": "name: CI\n"
                       "timeout-minutes: 5\njobs:\n  c:\n"
                       "    steps:\n      - run: sh run.sh\n"},
         True),
        ("step-level", {"ci.yml": "name: CI\njobs:\n  c:\n"
                        "    steps:\n"
                        "      - timeout-minutes: 5\n"
                        "      - run: sh run.sh\n"}, True),
        ("flow job", {"ci.yml": "name: CI\njobs:\n"
                      "  c: {timeout-minutes: 5}\n"
                      "    steps:\n      - run: sh run.sh\n"},
         True),
        ("no jobs", {"ci.yml": "name: CI\n" + good}, True),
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
        print("arch60-workflow-timeout-exact-boundary FAIL: %s"
              % failure)
    if failures:
        return 1
    print("arch60-workflow-timeout-exact-boundary-ok "
          "(%d workflows, %d timeout-minutes keys, exactly 5 "
          "only)" % (len(files), keys))
    return 0


if __name__ == "__main__":
    sys.exit(main())
