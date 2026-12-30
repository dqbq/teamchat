#!/usr/bin/env python3
"""arch-29: workflow failure-boundary guard.

arch-22..28 pinned uses: refs, token scope, checkout
credentials, triggers/secrets, script injection, WHERE
CI runs and HOW LONG -- but nothing stops a red verdict
being reported green. continue-on-error: true on a job
or step makes GitHub swallow that failure: sh run.sh
can fail every guard while the run still concludes
success, and every later verdict built on it lies.

Contract over .github/workflows/*: continue-on-error
may appear only as a plain mapping key with exactly
the value false (today it appears nowhere, so failures
propagate). true and its YAML spellings (yes/on/True),
expressions, quoted values and flow-map/inline forms
all fail -- each either masks a failure outright or
hides the value from a line guard. Comments are
stripped first, so naming the key in prose is fine.
An anchor/merge key cannot smuggle true in either:
the anchor definition is itself a scanned key line.
Workflow/jobs/steps floors stop vacuous passes; a
genuine need to tolerate a failure names itself here,
same commit, instead of flipping the key quietly.
Limit: declared, not measured -- a run: command can
still swallow its own exit code in shell; that stays
with review and arch-26's script boundary. Controls
first, under the arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
KEY = re.compile(r"^[ ]*(?:-[ ]+)?['\"]?continue-on-error"
                 r"['\"]?[ ]*:[ ]*(.*)$")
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
                            "nothing to fail proves nothing" % path)
        for num, line in enumerate(lines, 1):
            if "continue-on-error" not in line:
                continue
            keys += 1
            match = KEY.match(line)
            if not match:
                problems.append(
                    "%s:%d: continue-on-error in flow/inline form "
                    "hides its value; plain key, plain false, or "
                    "absent" % (path, num))
            elif match.group(1).strip() != "false":
                problems.append(
                    "%s:%d: continue-on-error %r masks failure; "
                    "only plain false (or absent) lets a red "
                    "run.sh stay red -- name any tolerated "
                    "failure in this guard, same commit"
                    % (path, num, match.group(1).strip()))
    return problems, keys


def synthetic_controls():
    """Each negative case must be caught."""
    def wf(body):
        return {"ci.yml": "name: CI\non: push\njobs:\n  c:\n"
                "    runs-on: ubuntu-latest\n" + body +
                "    steps:\n      - run: sh run.sh\n"}
    step = ("    steps:\n      - run: sh run.sh\n"
            "        continue-on-error: %s\n")
    # step cases carry their own steps: block, so build raw
    def raw(body):
        return {"ci.yml": "jobs:\n  c:\n" + body}
    good = wf("    # continue-on-error: true would lie\n"
              "    continue-on-error: false\n")
    cases = [
        ("positive", good, False),
        ("absent", wf(""), False),
        ("quoted key", wf("    'continue-on-error': false\n"), False),
        ("step false", raw(step % "false"), False),
        ("job true", wf("    continue-on-error: true\n"), True),
        ("step true", raw(step % "true"), True),
        ("yes", wf("    continue-on-error: yes\n"), True),
        ("on", wf("    continue-on-error: on\n"), True),
        ("True", wf("    continue-on-error: True\n"), True),
        ("quoted false", wf("    continue-on-error: 'false'\n"), True),
        ("expression", wf("    continue-on-error: "
                          "${{ vars.tolerate }}\n"), True),
        ("empty", wf("    continue-on-error:\n"), True),
        ("flow job", {"ci.yml": "jobs:\n  c: {continue-on-error: "
                      "true, steps: [{run: x}]}\n"}, True),
        ("flow false", raw("    steps:\n      - run: x\n"
                           "      - {run: y, "
                           "continue-on-error: false}\n"), True),
        ("anchor true", wf("    continue-on-error: &x true\n"), True),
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
            print("arch29-workflow-failure-boundary FAIL: %s" % failure)
        return 1
    print("arch29-workflow-failure-boundary-ok (%d workflows, "
          "%d continue-on-error keys, plain false only)"
          % (len(files), keys))
    return 0


if __name__ == "__main__":
    sys.exit(main())
