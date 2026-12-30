#!/usr/bin/env python3
"""arch-30: workflow condition-boundary guard.

arch-22..29 pinned uses: refs, token scope, checkout
credentials, triggers/secrets, script injection, WHERE
CI runs, HOW LONG, and failure masking -- but nothing
stops CI simply not running. An if: condition on a job
or step (if: false, a branch/event expression, even a
plausible-looking guard) makes GitHub skip that job or
step while the workflow still concludes success: sh
run.sh never executes, yet every later verdict built
on the green check lies, exactly as with arch-29's
continue-on-error but by skipping instead of masking.

Contract over .github/workflows/*: no if: key anywhere
(today it appears nowhere, so every job/step runs
unconditionally). Plain, quoted, dash-prefixed, empty,
expression and flow-map/inline forms all fail -- each
either skips work outright or hides the condition from
a line guard. A shell if inside a run: value and the
word in a name: value are data, not keys, and pass.
Comments are stripped first, so naming the key in
prose is fine. An anchor/merge key cannot smuggle a
condition in either: its definition is a scanned key
line. Workflow/jobs/steps floors stop vacuous passes;
a genuine conditional (e.g. upload-on-failure) names
itself here, same commit, instead of appearing quietly.
Limit: declared, not measured -- paths-ignore (arch-25
territory) and shell-level early exit stay elsewhere.
Controls first, under the arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
KEY = re.compile(r"^[ ]*(?:-[ ]+)?['\"]?if['\"]?[ ]*:")
FLOW = re.compile(r"[{,][ ]*['\"]?if['\"]?[ ]*:")
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")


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
    problems, keys = [], 0
    if len(files) < min_workflows:
        problems.append("only %d workflows found (floor %d); glob or "
                        "tree collapsed" % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        if not any(JOBS.match(l) for l in lines):
            problems.append("%s: no jobs: mapping" % path)
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step; a workflow with "
                            "nothing to skip proves nothing" % path)
        for num, line in enumerate(lines, 1):
            if KEY.match(line) or FLOW.search(line):
                keys += 1
                problems.append(
                    "%s:%d: if: condition can skip a job/step "
                    "while CI stays green; jobs/steps run "
                    "unconditionally, or name the conditional "
                    "in this guard, same commit" % (path, num))
    return problems, keys


def synthetic_controls():
    """Each negative case must be caught."""
    def wf(body):
        return {"ci.yml": "name: CI\non: push\njobs:\n  c:\n"
                "    runs-on: ubuntu-latest\n" + body +
                "    steps:\n      - run: sh run.sh\n"}
    def raw(body):
        return {"ci.yml": "jobs:\n  c:\n" + body}
    step = "    steps:\n      - run: sh run.sh\n        if: %s\n"
    cases = [
        ("absent", wf(""), False),
        ("comment", wf("    # if: false would skip CI\n"), False),
        ("shell if", raw("    steps:\n      - run: if true; "
                         "then sh run.sh; fi\n"), False),
        ("name word", raw("    steps:\n      - run: sh run.sh\n"
                          "      - name: check if: ready\n"
                          "        run: sh run.sh\n"), False),
        ("job false", wf("    if: false\n"), True),
        ("step false", raw(step % "false"), True),
        ("expression", wf("    if: ${{ github.ref == "
                          "'refs/heads/main' }}\n"), True),
        ("always", raw(step % "always()"), True),
        ("quoted key", wf("    'if': false\n"), True),
        ("dash key", raw("    steps:\n      - if: false\n"
                         "        run: sh run.sh\n"), True),
        ("empty", wf("    if:\n"), True),
        ("flow job", {"ci.yml": "jobs:\n  c: {if: false, "
                      "steps: [{run: x}]}\n"}, True),
        ("flow step", raw("    steps:\n      - {run: x, "
                          "if: false}\n"), True),
        ("anchor", wf("    if: &x false\n"), True),
        ("no jobs", {"ci.yml": "name: CI\non: push\n"}, True),
        ("no steps", {"ci.yml": "jobs:\n  c:\n"
                      "    runs-on: ubuntu-latest\n"}, True),
        ("workflow floor", {}, True),
    ]
    failures = []
    for name, files, expect in cases:
        problems, _ = check(files, 1 if name == "workflow floor" else 0)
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
    problems, keys = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    if failures:
        for failure in failures:
            print("arch30-workflow-condition-boundary FAIL: %s" % failure)
        return 1
    print("arch30-workflow-condition-boundary-ok (%d workflows, "
          "%d if: keys, unconditional only)" % (len(files), keys))
    return 0


if __name__ == "__main__":
    sys.exit(main())
