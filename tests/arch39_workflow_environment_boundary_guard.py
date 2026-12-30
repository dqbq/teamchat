#!/usr/bin/env python3
"""arch-39: workflow environment boundary guard.

arch-22..38 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets, injection,
runner, time, failure masking, if: skipping, env-file
state, artifacts, concurrency, trigger coverage, check
identity, shell/cwd and the container surface -- but
nothing pins the job's deployment-environment surface,
one of the gaps arch-38's verdict named (strategy:/
matrix:, environment:, run-name:, needs:). ci.yml is a
plain CI job: it builds, tests and uploads binaries, and
deploys nowhere. Add an environment: key to the job and
it silently becomes a deployment: GitHub attaches that
environment's protection rules (required reviewers, wait
timers, branch restrictions that can hold or refuse the
'CI / c' check arch-36 pinned), its environment-scoped
secrets and variables -- a second secret store beside
the repository secrets arch-25 pinned, reachable by
sh run.sh on push/PR code -- and a deployment URL/record
claiming this commit shipped somewhere it did not. Every
arch-22..38 guard stays green through all of it: the
steps run honestly, under deployment rules and secrets
nobody reviewed.

Contract over .github/workflows/*: no environment: key
at any level -- workflow, job, step-start
(`- environment:`), quoted-key and flow-map
(`- {run: ..., environment: ...}`) forms all count; a
genuine deployment job names itself here, same commit,
with its protection rules and secrets reviewed. Note
env: (step variables) is a different key and stays
allowed. Comments stripped quote-aware; workflow and
step floors stop vacuous passes. Limit: declared keys
only -- a key-shaped line inside a run: block scalar
fails closed, and YAML anchors cannot hide a key whose
definition line is itself checked. Controls first."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
LINE_KEY = re.compile(
    r"^[ ]*(?:-[ ]+)?['\"]?environment['\"]?[ ]*:")
FLOW_KEY = re.compile(r"[{,][ ]*['\"]?environment['\"]?[ ]*:")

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
    """Environment keys declared on one stripped line."""
    if LINE_KEY.match(line):
        return ["environment"]
    if "{" in line:
        return ["environment"] * len(FLOW_KEY.findall(line))
    return []

def check(files):
    """files: {path: text}. Returns (problems, key count)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the environment "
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
                    "%s:%d: %s: makes CI a deployment under "
                    "unreviewed protection rules/secrets; "
                    "name the need here, same commit"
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
        ("comment", wf("# environment: production\n" + good),
         False),
        ("env ok", wf(good + "        env:\n"
                      "          X: '1'\n"), False),
        ("echo ok", wf(good.replace(
            "sh run.sh", "echo environment: production")),
         False),
        ("scalar", wf(good.replace(
            "    steps:\n", "    environment: production\n"
            "    steps:\n")), True),
        ("map", wf(good.replace(
            "    steps:\n", "    environment:\n"
            "      name: production\n"
            "      url: https://example.invalid\n"
            "    steps:\n")), True),
        ("step-start", wf(good +
            "      - environment: production\n"
            "        run: true\n"), True),
        ("quoted", wf(good.replace(
            "    steps:\n", "    'environment': production\n"
            "    steps:\n")), True),
        ("flow step", wf(good +
            "      - {run: true, environment: prod}\n"), True),
        ("flow job", wf(
            "jobs: {c: {environment: production}}\n" + good),
         True),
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
        print("arch39-workflow-environment-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch39-workflow-environment-boundary-ok "
          "(%d workflow, %d environment keys, no deployment)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
