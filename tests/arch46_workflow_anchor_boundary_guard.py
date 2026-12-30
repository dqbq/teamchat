#!/usr/bin/env python3
"""arch-46: workflow YAML-anchor boundary guard.

arch-22..45 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets,
injection, runner, time, failure masking, if: skipping,
env-file state, artifacts, concurrency, trigger
coverage, check identity, shell/cwd, container,
deployment environment, job multiplication, the run
title, the job graph, the env: level, the cache
surface and delegation out of the scanned workflows --
but every one of them reads literal keys and values,
and YAML anchors, aliases and merge keys are the
indirection layer underneath those literals. A step
written `- *judged` is a step no step-shaped regex in
arch-22..45 ever sees; `<<: *base` inherits a whole
job mapping (runs-on, timeout, permissions) from a
definition the guards judged in another context, or
under a key GitHub ignores; `uses: *pinned` hides the
ref arch-22 pins and `if: *cond` the condition arch-30
bans. arch-37/40 named this only as a limit ("anchors
cannot hide a key whose definition line is itself
checked") -- the definition is checked, the alias site
where it takes effect is not, and nothing pins either.

Contract over .github/workflows/*: no anchor (&name),
no alias (*name) and no merge key (<<:) at any level,
block, flow-map and quoted-key forms count; a genuine
need names itself here, same commit, with the arch
guards taught to resolve the alias before judging.
Today ci.yml has none -- its quoted '*.md' glob and
the apt step's shell && are not anchors and stay
legal. Comments stripped quote-aware; workflow and
step floors stop vacuous passes. Limit: declared
tokens only -- an anchor-shaped shell glob or
background job inside run: fails closed, and YAML
tags (!!str) stay unpinned. Controls first, arch-18
cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
TOKEN = re.compile(r"([&*])([A-Za-z_][A-Za-z0-9_-]*)")
MERGE = re.compile(r"(?:^|[{,])[ ]*(?:-[ ]+)?['\"]?<<['\"]?[ ]*:")
# A YAML anchor/alias starts a node: it follows blanks or
# a flow indicator, and ends the node or precedes a value.
PREV_OK = set(" \t[{,:")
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
    """(kind, name) for each anchor/alias token in line."""
    found = []
    for m in TOKEN.finditer(line):
        prev = line[m.start() - 1] if m.start() else " "
        nxt = line[m.end():m.end() + 1]
        if prev not in PREV_OK:
            continue
        if nxt and nxt not in NEXT_OK:
            continue
        kind = "anchor" if m.group(1) == "&" else "alias"
        found.append((kind, m.group(0)))
    return found

def check(files):
    """files: {path: text}. Returns (problems, hits)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the anchor "
                        "boundary is pinned over nothing")
    total = 0
    for path in sorted(files):
        lines = [strip_comment(l)
                 for l in files[path].splitlines()]
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        for num, line in enumerate(lines, 1):
            if MERGE.search(line):
                total += 1
                problems.append(
                    "%s:%d: merge key <<: inherits a mapping "
                    "no arch-22..45 guard judges here; name "
                    "the need here, same commit"
                    % (path, num))
            for kind, name in tokens(line):
                total += 1
                problems.append(
                    "%s:%d: %s %s is YAML indirection -- "
                    "judged keys/values hide behind it; "
                    "name the need here, same commit"
                    % (path, num, kind, name))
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
        ("comment", wf("# &a *a <<: in prose\n" + good),
         False),
        ("shell ops", step(
            "      - run: echo hi && echo bye 2>&1\n"),
         False),
        ("shell glob", step(
            "      - run: echo *.txt\n"), False),
        ("quoted glob", step(
            "      - run: echo '*.md'\n"), False),
        ("anchor step", step(
            "      - &judged-step\n"
            "        run: sh run.sh\n"), True),
        ("alias step", step("      - *judged-step\n"),
         True),
        ("anchor value", wf(good.replace(
            "runs-on: ubuntu-latest",
            "runs-on: &runner ubuntu-latest")), True),
        ("alias uses", step(
            "      - uses: *checkout\n"), True),
        ("flow alias", step(
            "      - {uses: *checkout}\n"), True),
        ("flow anchor", step(
            "      - {run: &build sh run.sh}\n"), True),
        ("merge job", wf(good +
            "  d:\n    <<: *c\n"), True),
        ("merge quoted", wf(good +
            "  d:\n    '<<': *c\n"), True),
        ("alias list", wf(good +
            "  d:\n    needs: [*c]\n"), True),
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
        print("arch46-workflow-anchor-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch46-workflow-anchor-boundary-ok "
          "(%d workflow, %d anchor surface, none allowed)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
