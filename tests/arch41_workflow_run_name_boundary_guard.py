#!/usr/bin/env python3
"""arch-41: workflow run-name boundary guard.

arch-22..40 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets, injection,
runner, time, failure masking, if: skipping, env-file
state, artifacts, concurrency, trigger coverage, check
identity, shell/cwd, container, deployment environment
and job multiplication -- but nothing pins the run's
DISPLAY identity, one of the gaps arch-39/40's verdicts
named (run-name:, needs:). arch-36 pins name: CI and sole
job c, so the check is 'CI / c', yet a top-level run-name:
overrides the title every run shows in the Actions list
and notifications, replacing the default commit/PR title
a human keys on to tell which commit a verdict judged.
Worse, run-name: is an expression surface: a dynamic
value can embed untrusted event text (PR title, branch,
actor) into that title, so a crafted title can spoof a
release/green-looking run or bury the real one, while
every arch-22..40 guard stays green -- each pins what CI
does or is called as a check, not what a run calls
itself. needs: stays the named remaining gap.

Contract over .github/workflows/*: no run-name: key at
any level -- workflow, job, nested, step-start
(`- run-name:`), quoted-key and flow-map
(`{run: ..., run-name: ...}`) forms all count; a genuine
run title names itself here, same commit, with its
expression reviewed. Comments stripped quote-aware;
workflow and step floors stop vacuous passes. Limit:
declared keys only -- a key-shaped line inside a run:
block scalar fails closed, and YAML anchors cannot hide
a key whose definition line is itself checked. Controls
first."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
LINE_KEY = re.compile(
    r"^[ ]*(?:-[ ]+)?['\"]?(run-name)['\"]?[ ]*:")
FLOW_KEY = re.compile(
    r"[{,][ ]*['\"]?(run-name)['\"]?[ ]*:")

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

def keys_on(line):
    """Run-name keys declared on one stripped line."""
    match = LINE_KEY.match(line)
    if match:
        return [match.group(1)]
    if "{" in line:
        return FLOW_KEY.findall(line)
    return []

def check(files):
    """files: {path: text}. Returns (problems, key count)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the run-name "
                        "boundary is pinned over nothing")
    total = 0
    for path in sorted(files):
        lines = [strip_comment(l)
                 for l in files[path].splitlines()]
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        for num, line in enumerate(lines, 1):
            for key in keys_on(line):
                total += 1
                problems.append(
                    "%s:%d: %s: overrides the run title "
                    "arch-36's identity relies on; name "
                    "the need here, same commit"
                    % (path, num, key))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\njobs:\n  c:\n    runs-on: ubuntu-latest\n"
            "    steps:\n      - run: sh run.sh\n")
    def wf(body):
        return {".github/workflows/ci.yml": body}
    cases = [
        ("exact", wf(good), False),
        ("comment", wf("# run-name: spoof\n" + good), False),
        ("echo ok", wf(good.replace(
            "sh run.sh", "echo run-name: x")), False),
        ("static", wf("run-name: Release green\n" + good), True),
        ("dynamic", wf(
            "run-name: ${{ github.event.pull_request.title }}\n"
            + good), True),
        ("job level", wf(good.replace(
            "    steps:\n", "    run-name: x\n"
            "    steps:\n")), True),
        ("step-start", wf(good +
            "      - run-name: x\n        run: true\n"), True),
        ("quoted", wf("'run-name': x\n" + good), True),
        ("flow step", wf(good +
            "      - {run: true, run-name: x}\n"), True),
        ("flow top", wf("{run-name: x, name: CI}\n" + good), True),
        ("no steps", wf("name: CI\njobs:\n  c:\n"), True),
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
    files = {p.relative_to(ROOT).as_posix():
             p.read_text(errors="ignore")
             for pat in PATTERNS for p in sorted(ROOT.glob(pat))
             if p.is_file()}
    problems, found = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch41-workflow-run-name-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch41-workflow-run-name-boundary-ok "
          "(%d workflow, %d run-name keys, default title)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
