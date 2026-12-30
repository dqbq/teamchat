#!/usr/bin/env python3
"""arch-43: workflow env-level boundary guard.

arch-22..42 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets, injection,
runner, time, failure masking, if: skipping, env-file
state, artifacts, concurrency, trigger coverage, check
identity, shell/cwd, container, deployment environment,
job multiplication, the run title and the job graph --
but nothing pins the LEVEL of env:. arch-26/31/37
sanction env: only as the channel carrying a value into
a single step, yet env: is also legal at workflow and
job level, where it silently sets variables for EVERY
step: PATH reorders tool lookup for checkout, the apt
step, `sh run.sh` and upload-artifact alike, and
LD_PRELOAD/CC/CFLAGS reach into the binaries run.sh
builds and tests, so the verdict and the
teamchat-binaries artifact arch-32 pinned are produced
in an environment no guard reviewed. arch-31 bans
writing GITHUB_ENV from a step; the declarative form
of the same state propagation stays open, and every
arch-22..42 guard stays green through it.

Contract over .github/workflows/*: an env: key is
legal only inside the job's steps: list -- step-start
(`- env:`), step continuation and flow-step
(`- {run: ..., env: ...}`) forms stay the sanctioned
channel; env: at workflow level, job level (before or
after steps:, any indent), nested outside steps:,
quoted-key and flow-map forms elsewhere all count; a
genuine workflow/job variable names itself here, same
commit, with its reach over every step reviewed.
Comments stripped quote-aware; workflow and step
floors stop vacuous passes. Limit: declared keys
only -- a key-shaped line inside a run: block scalar
inside steps: reads as step env, one outside steps:
fails closed, and YAML anchors cannot hide a key
whose definition line is itself checked. Controls
first.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
LINE_KEY = re.compile(r"^([ ]*)(?:-[ ]+)?['\"]?(env)['\"]?[ ]*:")
FLOW_KEY = re.compile(r"[{,][ ]*['\"]?(env)['\"]?[ ]*:")
JOBS_KEY = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEPS_KEY = re.compile(r"^([ ]*)['\"]?steps['\"]?[ ]*:")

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

def env_keys_on(line):
    """env: keys declared on one stripped line."""
    match = LINE_KEY.match(line)
    if match:
        return [match.group(2)]
    if "{" in line:
        return FLOW_KEY.findall(line)
    return []

def check(files):
    """files: {path: text}. Returns (problems, env count)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the env level "
                        "is pinned over nothing")
    total = 0
    for path in sorted(files):
        lines = [strip_comment(l)
                 for l in files[path].splitlines()]
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        in_jobs = False
        steps_indent = None
        for num, line in enumerate(lines, 1):
            if not line.strip():
                continue
            indent = len(line) - len(line.lstrip(" "))
            if indent == 0:
                in_jobs = bool(JOBS_KEY.match(line))
                steps_indent = None
            elif steps_indent is not None \
                    and indent <= steps_indent \
                    and not line.lstrip(" ").startswith("- "):
                steps_indent = None
            match = STEPS_KEY.match(line)
            if in_jobs and match:
                steps_indent = len(match.group(1))
            for key in env_keys_on(line):
                total += 1
                if steps_indent is None:
                    problems.append(
                        "%s:%d: %s: outside steps: sets the "
                        "variable for every step; step-level "
                        "env: is the sanctioned channel, "
                        "name the need here, same commit"
                        % (path, num, key))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\njobs:\n  c:\n    runs-on: ubuntu-latest\n"
            "    steps:\n      - run: sh run.sh\n")
    def wf(body):
        return {".github/workflows/ci.yml": body}
    def job(extra):
        return wf(good.replace("    steps:\n", extra
                               + "    steps:\n"))
    cases = [
        ("exact", wf(good), False),
        ("comment", wf("# env: PATH\n" + good), False),
        ("echo ok", wf(good.replace(
            "sh run.sh", "echo env: x")), False),
        ("step env", wf(good + "        env:\n"
                        "          X: '1'\n"), False),
        ("step-start env", wf(good +
            "      - env: {X: '1'}\n        run: true\n"),
         False),
        ("flow step env", wf(good +
            "      - {run: true, env: {X: '1'}}\n"), False),
        ("environment not env", job(
            "    environment: prod\n"), False),
        ("workflow env", wf("env:\n  PATH: /tmp/x\n" + good),
         True),
        ("workflow env after jobs", wf(
            good + "env:\n  PATH: /tmp/x\n"), True),
        ("job env", job("    env:\n      LD_PRELOAD: x.so\n"),
         True),
        ("job env after steps", wf(
            good + "    env:\n      PATH: /tmp/x\n"), True),
        ("deep job env", wf(good.replace(
            "    runs-on:", "      env: {PATH: /tmp/x}\n"
            "    runs-on:")), True),
        ("quoted job env", job("    'env': {X: '1'}\n"), True),
        ("flow top env", wf("{name: CI, env: {X: '1'}}\n"
                            + good), True),
        ("flow job env", wf(
            "jobs: {c: {env: {X: '1'}, steps: [{run: x}]}}\n"
            + good), True),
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
        print("arch43-workflow-env-level-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch43-workflow-env-level-boundary-ok "
          "(%d workflow, %d env keys, step-level only)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
