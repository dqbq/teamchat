#!/usr/bin/env python3
"""arch-31: workflow environment-file boundary guard.

arch-22..30 pinned uses: refs, token scope, checkout
credentials, triggers/secrets, script injection, WHERE
CI runs, HOW LONG, failure masking and if: skipping --
but nothing stops a step mutating every later step. A
write to the GITHUB_ENV or GITHUB_PATH environment
files silently changes the environment / PATH search
order for all subsequent steps (a planted binary earlier
in PATH then runs in place of a trusted tool), and
GITHUB_OUTPUT / GITHUB_STATE smuggle cross-step state
past review; the deprecated ::set-env, ::add-path,
::set-output and ::save-state workflow commands do the
same from plain stdout. That is a state-propagation
boundary, distinct from arch-30's condition skipping
and arch-29's failure masking: the steps all run and
report honestly, but not in the environment reviewed.

Contract over .github/workflows/*: none of those four
environment-file names and none of those four commands
appear anywhere (today none do; env: values entering a
single step, arch-26's sanctioned channel, stay legal).
Plain, quoted, braced, block-scalar and flow forms all
count, since the shell and Actions see them alike.
Comments are stripped first, so naming the ban in prose
is fine. Workflow/jobs/steps floors stop vacuous
passes; a genuine cross-step need names itself here,
same commit, instead of appearing quietly. Limit:
declared, not measured -- a token assembled at runtime
(GITHUB_''ENV, a variable holding the name) and writes
from inside run.sh itself stay review's job. Controls
first, under the arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
ENV_FILE = re.compile(r"\bGITHUB_(?:ENV|PATH|OUTPUT|STATE)\b")
COMMAND = re.compile(
    r"::[ ]*(?:set-env|add-path|set-output|save-state)\b",
    re.IGNORECASE)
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
    """files: {path: text}. Returns (problems, hit count)."""
    problems, hits = [], 0
    if len(files) < min_workflows:
        problems.append("only %d workflows found (floor %d); glob or "
                        "tree collapsed" % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        if not any(JOBS.match(l) for l in lines):
            problems.append("%s: no jobs: mapping" % path)
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step; a workflow with "
                            "nothing to mutate proves nothing" % path)
        for num, line in enumerate(lines, 1):
            if ENV_FILE.search(line) or COMMAND.search(line):
                hits += 1
                problems.append(
                    "%s:%d: environment-file / workflow-command "
                    "state crosses steps unseen; keep state in "
                    "the step (env:), or name the need in this "
                    "guard, same commit" % (path, num))
    return problems, hits


def synthetic_controls():
    """Each negative case must be caught."""
    def wf(body):
        return {"ci.yml": "name: CI\non: push\njobs:\n  c:\n"
                "    runs-on: ubuntu-latest\n"
                "    steps:\n      - run: sh run.sh\n" + body}
    def raw(body):
        return {"ci.yml": "jobs:\n  c:\n" + body}
    step = "    steps:\n      - run: %s\n"
    cases = [
        ("absent", wf(""), False),
        ("comment", wf("      # never write GITHUB_ENV here\n"),
         False),
        ("env value", raw(step % "sh run.sh\n        env:\n"
                          "          FOO: bar\n"), False),
        ("lowercase", raw(step % "echo $github_env\n"), False),
        ("env file", raw(step % "echo X=1 >> $GITHUB_ENV\n"), True),
        ("path file", raw(step % "echo /tmp/x >> ${GITHUB_PATH}\n"),
         True),
        ("output file", raw(step % 'echo "k=v" >> "$GITHUB_OUTPUT"\n'),
         True),
        ("state file", raw(step % "echo k=v >> $GITHUB_STATE\n"),
         True),
        ("set-env", raw(step % "echo ::set-env name=X::1\n"), True),
        ("add-path", raw(step % "echo ::add-path::/tmp/x\n"), True),
        ("set-output", raw(step % "echo ::set-output name=k::v\n"),
         True),
        ("save-state", raw(step % "echo ::save-state name=k::v\n"),
         True),
        ("block scalar", raw("    steps:\n      - run: |\n"
                             "          echo X=1 >> $GITHUB_ENV\n"),
         True),
        ("flow step", raw("    steps:\n      - {run: 'echo x >> "
                          "$GITHUB_PATH'}\n"), True),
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
    problems, hits = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    if failures:
        for failure in failures:
            print("arch31-workflow-env-file-boundary FAIL: %s" % failure)
        return 1
    print("arch31-workflow-env-file-boundary-ok (%d workflows, "
          "%d env-file hits, step-local state only)"
          % (len(files), hits))
    return 0


if __name__ == "__main__":
    sys.exit(main())
