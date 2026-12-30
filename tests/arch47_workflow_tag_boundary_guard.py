#!/usr/bin/env python3
"""arch-47: workflow YAML-tag boundary guard.

arch-22..46 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets,
injection, runner, time, failure masking, if: skipping,
env-file state, artifacts, concurrency, trigger
coverage, check identity, shell/cwd, container,
deployment environment, job multiplication, the run
title, the job graph, the env: level, the cache
surface, delegation and YAML anchors/aliases -- but
arch-46 named its own limit: "YAML tags (!!str) stay
unpinned". A tag is the type layer under the literals
every arch guard reads: `uses: !!str owner/repo@main`
puts !!str where arch-22 expects the ref it pins,
`runs-on: !runner self-hosted` and `if: !!str false`
retype values arch-27/30 judge as plain scalars, a
verbatim `!<tag:...>` or a %TAG directive redefines
what a handle even means, and a tagged key
(`!!str on:`) is a key no key-shaped regex matches.
Whether GitHub honours, coerces or rejects a given
tag is parser behaviour no guard here models -- the
judged text and the executed node can diverge either
way, silently.

Contract over .github/workflows/*: no YAML tag at any
level -- core (!!str), local (!name), verbatim
(!<...>) and the %TAG directive that defines handles
all count, block and flow forms alike; a genuine need
names itself here, same commit, with the arch guards
taught to strip/resolve the tag before judging.
Today ci.yml has none. Comments stripped quote-aware;
workflow and step floors stop vacuous passes. Limits:
declared tokens only -- a tag-shaped shell word inside
run: fails closed, expression negation (!cancelled(),
!=) is not a tag and stays legal, quoted '!str' is a
plain scalar, and the %YAML directive / explicit-key
(?) forms stay unpinned. Controls first, arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
TAG = re.compile(r"!(?:<[^>\s]*>|[A-Za-z0-9_!][\w\-./#;?@&=+$,~%']*)?")
DIRECTIVE = re.compile(r"^%TAG(?:[ \t]|$)")
# A YAML tag starts a node: it follows blanks or a flow
# indicator, and ends the node or precedes its value.
PREV_OK = set(" \t[{,:-")
NEXT_OK = set(" \t]},:")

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

def tokens(line):
    """Tag tokens in line, as written."""
    found = []
    for m in TAG.finditer(line):
        prev = line[m.start() - 1] if m.start() else " "
        nxt = line[m.end():m.end() + 1]
        if prev not in PREV_OK:
            continue
        if nxt and nxt not in NEXT_OK:
            continue
        found.append(m.group(0))
    return found

def check(files):
    """files: {path: text}. Returns (problems, hits)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the tag "
                        "boundary is pinned over nothing")
    total = 0
    for path in sorted(files):
        lines = [strip_comment(l)
                 for l in files[path].splitlines()]
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        for num, line in enumerate(lines, 1):
            if DIRECTIVE.match(line):
                total += 1
                problems.append(
                    "%s:%d: %%TAG directive redefines tag "
                    "handles no arch-22..46 guard resolves; "
                    "name the need here, same commit"
                    % (path, num))
            for name in tokens(line):
                total += 1
                problems.append(
                    "%s:%d: tag %s retypes a judged node -- "
                    "literal guards read the tag, not the "
                    "value; name the need here, same commit"
                    % (path, num, name))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\non:\n  push:\n"
            "    paths-ignore: ['docs/**', '*.md']\n"
            "jobs:\n  c:\n    runs-on: ubuntu-latest\n"
            "    steps:\n"
            "      - uses: actions/checkout@v4\n"
            "      - run: sudo apt-get update -qq && "
            "sudo apt-get install -y -qq libsqlite3-dev\n"
            "      - run: sh run.sh\n")
    def wf(body):
        return {".github/workflows/ci.yml": body}
    def step(extra):
        return wf(good + extra)
    cases = [
        ("exact", wf(good), False),
        ("comment", wf("# !!str !x %TAG in prose\n" + good),
         False),
        ("negation", step(
            "      - if: ${{ !cancelled() }}\n"
            "        run: echo ok\n"), False),
        ("not-equal", step(
            "      - if: github.ref != 'x'\n"
            "        run: echo ok\n"), False),
        ("quoted tag", step(
            "      - run: echo '!!str'\n"), False),
        ("shell bang", step(
            "      - run: echo hi!\n"), False),
        ("core tag uses", step(
            "      - uses: !!str actions/checkout@main\n"),
         True),
        ("local tag runner", wf(good.replace(
            "runs-on: ubuntu-latest",
            "runs-on: !runner self-hosted")), True),
        ("verbatim tag", step(
            "      - run: !<tag:x,2026:cmd> sh run.sh\n"),
         True),
        ("tagged key", wf(good.replace(
            "on:", "!!str on:")), True),
        ("flow tag", step(
            "      - {run: !!str sh run.sh}\n"), True),
        ("tag list", wf(good +
            "  d:\n    needs: [!!str c]\n"), True),
        ("tag directive", wf(
            "%TAG !e! tag:example.com,2026:\n---\n" + good),
         True),
        ("bare bang node", step(
            "      - !\n        run: sh run.sh\n"), True),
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
             for pat in PATTERNS
             for p in sorted(ROOT.glob(pat)) if p.is_file()}
    problems, found = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch47-workflow-tag-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch47-workflow-tag-boundary-ok "
          "(%d workflow, %d tag surface, none allowed)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
