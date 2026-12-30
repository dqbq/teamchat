#!/usr/bin/env python3
"""arch-42: workflow needs boundary guard.

arch-22..41 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets, injection,
runner, time, failure masking, if: skipping, env-file
state, artifacts, concurrency, trigger coverage, check
identity, shell/cwd, container, deployment environment,
job multiplication and the run title -- but nothing pins
the job dependency graph, the gap arch-39/40/41's verdicts
named last (needs:). ci.yml is one job, 'CI / c', with an
empty graph: it runs on the triggering commit, and its
verdict and teamchat-binaries artifact are that commit's.
Add needs: and a job silently waits on a predecessor --
and is skipped, not failed, when that predecessor fails
or is itself skipped, unless an if: always() arch-30
constrains says otherwise -- so a second job can gate,
delay or quietly suppress the verdict and the binary
upload behind a predecessor no guard reviewed, while
every arch-22..41 guard stays green: each pins what the
one job does, not what it waits for. A needs: typo or
cycle likewise only surfaces as a workflow that never
starts, not as a red check anyone can read.

Contract over .github/workflows/*: no needs: key at any
level -- workflow, job, nested, step-start (`- needs:`),
quoted-key and flow-map (`{needs: c, ...}`) forms all
count, scalar, flow-list and block-list values alike; a
genuine dependency names itself here, same commit, with
its skip/failure semantics reviewed. Comments stripped
quote-aware; workflow and step floors stop vacuous
passes. Limit: declared keys only -- a key-shaped line
inside a run: block scalar fails closed, YAML anchors
cannot hide a key whose definition line is itself
checked, and a needs.* outputs context without the key
is invalid YAML-side anyway. Controls first."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
LINE_KEY = re.compile(
    r"^[ ]*(?:-[ ]+)?['\"]?(needs)['\"]?[ ]*:")
FLOW_KEY = re.compile(
    r"[{,][ ]*['\"]?(needs)['\"]?[ ]*:")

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
    """Needs keys declared on one stripped line."""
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
        problems.append("no workflow files -- the needs "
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
                    "%s:%d: %s: adds an unreviewed job "
                    "dependency to the empty graph; name "
                    "the need here, same commit"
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
        ("comment", wf("# needs: c\n" + good), False),
        ("echo ok", wf(good.replace(
            "sh run.sh", "echo needs: c")), False),
        ("scalar", job("    needs: c\n"), True),
        ("flow list", job("    needs: [c, d]\n"), True),
        ("block list", job("    needs:\n      - c\n"), True),
        ("quoted", job("    'needs': c\n"), True),
        ("space colon", job("    needs : c\n"), True),
        ("step-start", wf(good +
            "      - needs: c\n        run: true\n"), True),
        ("flow job", wf(
            "jobs: {c: {needs: d, steps: [{run: x}]}}\n"
            + good), True),
        ("flow step", wf(good +
            "      - {run: true, needs: c}\n"), True),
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
        print("arch42-workflow-needs-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch42-workflow-needs-boundary-ok "
          "(%d workflow, %d needs keys, empty job graph)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
