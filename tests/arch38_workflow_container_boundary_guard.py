#!/usr/bin/env python3
"""arch-38: workflow container boundary guard.

arch-22..37 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets, injection,
runner, time, failure masking, if: skipping, env-file
state, artifacts, concurrency, trigger coverage, check
identity and the shell/cwd a run: step executes in -- but
nothing pins the job's container surface, the gap arch-37
named in its own verdict. ci.yml runs directly on the
GitHub-hosted ubuntu-latest image arch-27 pinned, with
the default shell/cwd arch-37 pinned. Add a container:
block and every step instead runs inside an image named
by a floating tag or an unreviewed registry, with its
own credentials:, options: (--privileged, --network
host, extra volumes) and entrypoint -- the apt step,
`sh run.sh` and the artifact paths then prove that
image, not the runner every other guard assumed. Add
services: and unreviewed sidecar containers join the
job's network beside the checked-out code, holding
their own credentials and ports, while arch-22..37 all
stay green: the steps run honestly, in an environment
nobody reviewed.

Contract over .github/workflows/*: no container: or
services: key at any level -- workflow, job, step-start
(`- container:`), quoted-key and flow-map
(`- {run: ..., services: ...}`) forms all count; a
genuine need for a job image or sidecar names itself
here, same commit, with its image pinned. Comments
stripped quote-aware; workflow and step floors stop
vacuous passes. Limit: declared keys only -- a
key-shaped line inside a run: block scalar fails
closed, and YAML anchors cannot hide a key whose
definition line is itself checked. Controls first."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
KEYS = r"(container|services)"
LINE_KEY = re.compile(
    r"^[ ]*(?:-[ ]+)?['\"]?" + KEYS + r"['\"]?[ ]*:")
FLOW_KEY = re.compile(r"[{,][ ]*['\"]?" + KEYS + r"['\"]?[ ]*:")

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
    """Container keys declared on one stripped line."""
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
        problems.append("no workflow files -- the container "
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
                    "%s:%d: %s: replaces/sidecars the hosted "
                    "runner image every step assumes; name "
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
        ("comment", wf("# container: node:18\n" + good), False),
        ("env ok", wf(good + "        env:\n"
                      "          X: '1'\n"), False),
        ("echo ok", wf(good.replace(
            "sh run.sh", "echo container: node")), False),
        ("container scalar", wf(good.replace(
            "    steps:\n", "    container: node:18\n"
            "    steps:\n")), True),
        ("container map", wf(good.replace(
            "    steps:\n", "    container:\n"
            "      image: node:18\n"
            "      options: --privileged\n    steps:\n")), True),
        ("services", wf(good.replace(
            "    steps:\n", "    services:\n"
            "      redis:\n        image: redis\n"
            "    steps:\n")), True),
        ("step-start container", wf(good +
            "      - container: node:18\n"
            "        run: true\n"), True),
        ("quoted services", wf(good.replace(
            "    steps:\n", "    'services': {}\n"
            "    steps:\n")), True),
        ("flow services", wf(good +
            "      - {run: true, services: {}}\n"), True),
        ("flow container", wf(
            "jobs: {c: {container: node:18}}\n" + good), True),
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
        print("arch38-workflow-container-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch38-workflow-container-boundary-ok "
          "(%d workflow, %d container keys, hosted image)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
