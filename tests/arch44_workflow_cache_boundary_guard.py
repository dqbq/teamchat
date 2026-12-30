#!/usr/bin/env python3
"""arch-44: workflow cache boundary guard.

arch-22..43 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets,
injection, runner, time, failure masking, if: skipping,
env-file state, artifacts, concurrency, trigger
coverage, check identity, shell/cwd, container,
deployment environment, job multiplication, the run
title, the job graph and the env: level -- but nothing
pins the CACHE surface. arch-32 banned download-
artifact as stored-blob ingress, yet actions/cache
(and its /restore, /save forms) is the same ingress
with a longer memory: a blob saved by an earlier run --
including a pull_request run of unreviewed code, whose
cache scope a later main run can restore from via
restore-keys: prefix fallback -- is unpacked into the
workspace before `sh run.sh`, so a planted header,
object or tool earlier in PATH stands in for judged
code and the verdict and teamchat-binaries artifact
arch-32 pinned are no longer purely this commit's.
arch-22 only pins the ref, so actions/cache@v4 passes
it, and setup-* actions smuggle the same store in
through a with: cache: input no guard reads.

Contract over .github/workflows/*: no cache action
(a uses: value whose path has a cache segment --
actions/cache, actions/cache/restore, a fork's cache)
and no cache:, cache-dependency-path: or restore-keys:
key at any level -- step-start, quoted-key and flow-map
forms all count; a genuine cache need names itself
here, same commit, with its key, restore scope and
poisoning reach reviewed. Comments stripped
quote-aware; workflow and step floors stop vacuous
passes. Limit: declared keys/uses only -- a key-shaped
line inside a run: block scalar fails closed, and a
cache restored by run.sh itself stays review's job.
Controls first, under arch-18's cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
USES = re.compile(r"uses['\"]?[ ]*:[ ]*['\"]?([^\s,'\"}]+)")
LINE_KEY = re.compile(
    r"^[ ]*(?:-[ ]+)?['\"]?"
    r"(cache|cache-dependency-path|restore-keys)['\"]?[ ]*:")
FLOW_KEY = re.compile(
    r"[{,][ ]*['\"]?"
    r"(cache|cache-dependency-path|restore-keys)['\"]?[ ]*:")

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

def is_cache_action(value):
    """uses: value whose action path has a cache segment."""
    target = value.rsplit("@", 1)[0]
    return "cache" in target.split("/")

def check(files):
    """files: {path: text}. Returns (problems, hits)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the cache "
                        "boundary is pinned over nothing")
    total = 0
    for path in sorted(files):
        lines = [strip_comment(l)
                 for l in files[path].splitlines()]
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        for num, line in enumerate(lines, 1):
            for value in USES.findall(line):
                if is_cache_action(value):
                    total += 1
                    problems.append(
                        "%s:%d: uses: %s restores a stored "
                        "blob from an earlier run into the "
                        "judge; name the need here, same "
                        "commit" % (path, num, value))
            match = LINE_KEY.match(line)
            keys = [match.group(1)] if match else \
                FLOW_KEY.findall(line) if "{" in line else []
            for key in keys:
                total += 1
                problems.append(
                    "%s:%d: %s: opens the cache store "
                    "arch-32's artifact ban left unguarded; "
                    "name the need here, same commit"
                    % (path, num, key))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\njobs:\n  c:\n    runs-on: ubuntu-latest\n"
            "    steps:\n"
            "      - uses: actions/checkout@v4\n"
            "      - run: sh run.sh\n"
            "      - uses: actions/upload-artifact@v4\n")
    def wf(body):
        return {".github/workflows/ci.yml": body}
    def step(extra):
        return wf(good + extra)
    cases = [
        ("exact", wf(good), False),
        ("comment", wf("# no actions/cache or cache: here\n"
                       + good), False),
        ("echo ok", wf(good.replace(
            "sh run.sh", "echo cache: x")), False),
        ("cachet key", step(
            "      - run: true\n        cachet: 1\n"), False),
        ("cache action", step(
            "      - uses: actions/cache@v4\n"), True),
        ("cache restore", step(
            "      - uses: actions/cache/restore@v4\n"), True),
        ("cache save quoted", step(
            "      - uses: 'actions/cache/save@v4'\n"), True),
        ("fork cache", step(
            "      - uses: evil/cache@v1\n"), True),
        ("flow cache action", step(
            "      - {uses: actions/cache@v4}\n"), True),
        ("setup cache input", step(
            "      - uses: actions/setup-python@v5\n"
            "        with:\n          cache: pip\n"), True),
        ("restore-keys", step(
            "      - uses: actions/cache@v4\n"
            "        with:\n          restore-keys: x-\n"), True),
        ("cache-dependency-path", step(
            "      - run: true\n        with:\n"
            "          cache-dependency-path: x\n"), True),
        ("quoted cache key", step(
            "      - run: true\n        'cache': pip\n"), True),
        ("step-start cache", step(
            "      - cache: pip\n        run: true\n"), True),
        ("flow cache key", step(
            "      - {run: true, cache: pip}\n"), True),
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
        print("arch44-workflow-cache-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch44-workflow-cache-boundary-ok "
          "(%d workflow, %d cache surface, none allowed)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
