#!/usr/bin/env python3
"""arch-64: workflow step-level-key-exact boundary guard.

arch-62 made the top-level key set exact and arch-63
the job's, but one level down each step's own key set
is only judged key by key: arch-56 pins the steps:
sequence, arch-55 the run: commands, arch-54/61 the
uses: refs and arch-32 the upload inputs. An unknown
or future step-level key nobody reviewed -- env:, id:,
if:, continue-on-error:, shell:, working-directory:,
timeout-minutes: -- or a duplicated, missing or
reordered known key whose own guard reads first-match
passes every exact guard while GitHub adopts that
surface inside the one job this project trusts. Exact
twin of arch-63, one level down at each step's keys.

Contract over .github/workflows/*: inside steps:, the
step key sequences, in file order, are exactly
[uses, with], [run], [run], [uses, with] (quoted ok);
uses:/run: carry an inline scalar and with: is a bare
block mapping. Step entries sit at indent 6 ('- key:')
with continuation keys at indent 8; any other indent
6/8 line inside steps: fails closed, deeper lines are
the with: inputs, their own guards' contract.
Comments stripped quote-aware; jobs/steps floors stop
vacuous passes. Limit: declared, not measured -- values
under each key stay their own guards' contract, a
key-shaped line in a run: block scalar fails closed,
and a genuine new step or step-level key names itself
here, same commit. Controls first, arch-18 cap
(200 lines / 9000 bytes).
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEPS = re.compile(r"^    ['\"]?steps['\"]?[ ]*:[ ]*$")
STEP = re.compile(r"^      - ['\"]?([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")
CONT = re.compile(r"^        ['\"]?([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")
EXACT = [["uses", "with"], ["run"], ["run"], ["uses", "with"]]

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
        if not any(STEPS.match(l) for l in lines):
            problems.append("%s: no steps: sequence" % path)
        found, in_steps = [], False
        for num, line in enumerate(lines, 1):
            if not line:
                continue
            if STEPS.match(line):
                in_steps = True
                continue
            indent = len(line) - len(line.lstrip(" "))
            if indent <= 4:
                in_steps = False
                continue
            if not in_steps or indent not in (6, 8):
                continue
            match = STEP.match(line) if indent == 6 else CONT.match(line)
            if not match:
                problems.append("%s:%d: not a plain step key: entry "
                                "inside steps: %r" % (path, num, line))
                continue
            key, value = match.group(1), match.group(2).strip()
            if indent == 6:
                found.append([key])
            elif not found:
                problems.append("%s:%d: step-level key %s: before "
                                "any step" % (path, num, key))
                found.append([key])
            else:
                found[-1].append(key)
            if key in ("uses", "run") and not value:
                problems.append("%s:%d: %s: must carry its inline "
                                "scalar" % (path, num, key))
            if key == "with" and value:
                problems.append("%s:%d: with: must be a bare block "
                                "mapping, not %r" % (path, num, value))
        total += sum(len(step) for step in found)
        if found != EXACT:
            problems.append(
                "%s: step-level keys must be exactly %r in order, "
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
           "      - run: sudo apt-get install -y libsqlite3-dev\n"
           "      - run: sh run.sh\n"
           "      - uses: actions/upload-artifact@v4\n"
           "        with:\n          name: teamchat-binaries\n"
           "          path: |\n            teamchat\n")
    def wf(text):
        return {"ci.yml": text}
    cases = [
        ("exact", wf(top), False),
        ("quoted", wf(top.replace("- uses:", "- 'uses':")
                      .replace("        with:", '        "with":')), False),
        ("comment", wf(top.replace(
            "      - run: sh run.sh",
            "      # env: x\n      - run: sh run.sh")), False),
        ("step env", wf(top.replace(
            "      - run: sh run.sh\n",
            "      - run: sh run.sh\n        env:\n          A: b\n")), True),
        ("step if", wf(top.replace(
            "      - run: sh run.sh\n",
            "      - if: always()\n        run: sh run.sh\n")), True),
        ("continue-on-error", wf(top.replace(
            "      - run: sh run.sh\n",
            "      - run: sh run.sh\n"
            "        continue-on-error: true\n")), True),
        ("missing with", wf(top.replace(
            "        with:\n          persist-credentials: false\n",
            "")), True),
        ("duplicate with", wf(top.replace(
            "      - run: sudo",
            "        with:\n          x: y\n      - run: sudo")), True),
        ("reordered", wf(top.replace(
            "      - uses: actions/checkout@v4\n        with:\n",
            "      - with:\n        uses: actions/checkout@v4\n")), True),
        ("extra step", wf(top + "      - run: echo hi\n"), True),
        ("missing step", wf(top.replace(
            "      - run: sh run.sh\n", "")), True),
        ("renamed", wf(top.replace("- uses:", "- use:", 1)), True),
        ("flow with", wf(top.replace(
            "        with:\n          persist-credentials: false\n",
            "        with: {persist-credentials: false}\n")), True),
        ("bare run", wf(top.replace(
            "      - run: sh run.sh\n", "      - run:\n")), True),
        ("no steps", wf(top.replace("    steps:\n", "    stepz:\n")), True),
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
        print("arch64-workflow-step-level-key-exact-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch64-workflow-step-level-key-exact-boundary-ok "
          "(%d workflows, %d step-level keys, exactly "
          "uses+with/run/run/uses+with)"
          % (len(files), keys))
    return 0


if __name__ == "__main__":
    sys.exit(main())
