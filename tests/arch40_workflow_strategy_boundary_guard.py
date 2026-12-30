#!/usr/bin/env python3
"""arch-40: workflow strategy/matrix boundary guard.

arch-22..39 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets, injection,
runner, time, failure masking, if: skipping, env-file
state, artifacts, concurrency, trigger coverage, check
identity, shell/cwd, container and deployment environment
-- but nothing pins the job-multiplication surface, one
of the gaps arch-39's verdict named (strategy:/matrix:,
run-name:, needs:). ci.yml is one job, 'CI / c', building
and testing one commit once. Add strategy:/matrix: and
that job silently becomes N legs: the check arch-36
pinned forks into 'CI / c (leg)' names nobody required,
fail-fast (the default) cancels sibling legs on the first
failure so the verdict covers only part of the matrix,
include:/exclude: combos can add legs no reviewer listed,
matrix values become a new context feeding runs-on:/env:/
run: lines the other guards read as literals, and every
leg uploads the same teamchat-binaries artifact arch-32
pinned, so which leg's binary was judged is ambiguous.
Every arch-22..39 guard stays green through all of it.

Contract over .github/workflows/*: no strategy: or
matrix: key at any level -- workflow, job, nested,
step-start (`- strategy:`), quoted-key and flow-map
(`- {run: ..., matrix: ...}`) forms all count; a genuine
matrix names itself here, same commit, with its legs,
fail-fast choice and artifact naming reviewed. Comments
stripped quote-aware; workflow and step floors stop
vacuous passes. Limit: declared keys only -- a key-shaped
line inside a run: block scalar fails closed, and YAML
anchors cannot hide a key whose definition line is itself
checked. Controls first."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
LINE_KEY = re.compile(
    r"^[ ]*(?:-[ ]+)?['\"]?(strategy|matrix)['\"]?[ ]*:")
FLOW_KEY = re.compile(
    r"[{,][ ]*['\"]?(strategy|matrix)['\"]?[ ]*:")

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
    """Strategy/matrix keys declared on one stripped line."""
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
        problems.append("no workflow files -- the strategy "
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
                    "%s:%d: %s: multiplies the single CI job "
                    "into unreviewed matrix legs; name the "
                    "need here, same commit"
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
        ("comment", wf("# strategy: matrix\n" + good), False),
        ("echo ok", wf(good.replace(
            "sh run.sh", "echo strategy: matrix")), False),
        ("strategy", wf(good.replace(
            "    steps:\n", "    strategy:\n"
            "      fail-fast: false\n"
            "    steps:\n")), True),
        ("nested matrix", wf(good.replace(
            "    steps:\n", "    strategy:\n"
            "      matrix:\n        os: [ubuntu-latest]\n"
            "    steps:\n")), True),
        ("matrix alone", wf(good.replace(
            "    steps:\n", "    matrix:\n"
            "      os: [ubuntu-latest]\n    steps:\n")), True),
        ("step-start", wf(good +
            "      - strategy: {}\n        run: true\n"), True),
        ("quoted", wf(good.replace(
            "    steps:\n", "    'matrix': {}\n"
            "    steps:\n")), True),
        ("flow step", wf(good +
            "      - {run: true, strategy: {}}\n"), True),
        ("flow job", wf(
            "jobs: {c: {strategy: {matrix: {os: [x]}}}}\n"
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
        print("arch40-workflow-strategy-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch40-workflow-strategy-boundary-ok "
          "(%d workflow, %d strategy/matrix keys, one job)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
