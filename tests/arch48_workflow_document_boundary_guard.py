#!/usr/bin/env python3
"""arch-48: workflow YAML-document boundary guard.

arch-22..47 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets,
injection, runner, time, failure masking, if: skipping,
env-file state, artifacts, concurrency, trigger
coverage, check identity, shell/cwd, container,
deployment environment, job multiplication, the run
title, the job graph, the env: level, the cache
surface, delegation, YAML anchors/aliases and YAML
tags -- but arch-47 named its own limit: "the %YAML
directive / explicit-key (?) forms stay unpinned".
Those are the document layer under every literal the
guards read. A %YAML 1.1 directive revives YAML 1.1
scalar resolution, where the unquoted `on:` arch-35
judges as the trigger key resolves as boolean true;
an explicit key (`? on` with its `:` value line, or
`{? run: ...}` in flow) is a key no key-shaped regex
in arch-22..47 matches, so the node it introduces is
judged by nobody; and document markers (--- / ...)
split the file into documents the guards scan as one
text while the parser executes one document -- or
rejects the file -- either way judged text and
executed node diverge silently.

Contract over .github/workflows/*: one implicit
document only -- no %YAML or reserved %-directive
(%TAG stays arch-47's), no explicit key (?) at any
level, block or flow, and no document start/end
marker (--- / ...) at column zero; a genuine need
names itself here, same commit, with the arch guards
taught to resolve the document before judging. Today
ci.yml has none. Comments stripped quote-aware;
workflow and step floors stop vacuous passes. Limits:
declared tokens only -- a marker- or key-shaped shell
word inside a block scalar at column zero / line
start fails closed, quoted '?'/---' scalars and the
expression ternary (? :) stay legal, and encoding
forms (BOM, CRLF, tabs) stay unpinned. Controls
first, arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
DIRECTIVE = re.compile(r"^%(?!TAG(?:[ \t]|$))[A-Za-z][\w-]*")
MARKER = re.compile(r"^(?:---|\.\.\.)(?:[ ]|$)")
EXPLICIT = re.compile(
    r"(?:^[ ]*(?:-[ ]+)?|[{,][ ]*)\?(?:[ ]|$)")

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

def check(files):
    """files: {path: text}. Returns (problems, hits)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the document "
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
                    "%s:%d: %%-directive redefines the "
                    "document no arch-22..47 guard "
                    "resolves; name the need here, "
                    "same commit" % (path, num))
            if MARKER.match(line):
                total += 1
                problems.append(
                    "%s:%d: document marker %s splits "
                    "the file guards scan as one text; "
                    "name the need here, same commit"
                    % (path, num, line[:3]))
            if EXPLICIT.search(line):
                total += 1
                problems.append(
                    "%s:%d: explicit key (?) is a key "
                    "no key-shaped guard regex matches; "
                    "name the need here, same commit"
                    % (path, num))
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
        ("comment", wf("# %YAML 1.1 ? on --- ...\n" + good),
         False),
        ("quoted marker", step(
            "      - run: echo '---'\n"), False),
        ("quoted key", step(
            "      - run: echo '? on'\n"), False),
        ("ternary", step(
            "      - if: ${{ github.ref == 'x' "
            "? 'a' : 'b' }}\n"
            "        run: echo ok\n"), False),
        ("glob question", wf(good.replace(
            "'*.md'", "'?.md'")), False),
        ("shell question", step(
            "      - run: echo ready?\n"), False),
        ("yaml directive", wf("%YAML 1.1\n---\n" + good),
         True),
        ("reserved directive", wf("%FOO bar\n---\n" + good),
         True),
        ("explicit trigger key", wf(good.replace(
            "on:\n  push:", "? on\n:\n  push:")), True),
        ("explicit step key", step(
            "      - ? uses\n"
            "        : actions/checkout@main\n"), True),
        ("flow explicit key", step(
            "      - {? run: sh run.sh}\n"), True),
        ("document start", wf("---\n" + good), True),
        ("document start value", wf(
            "--- name: CI\n" + good), True),
        ("document end", wf(good + "...\nname: Other\n"),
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
             for pat in PATTERNS
             for p in sorted(ROOT.glob(pat)) if p.is_file()}
    problems, found = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch48-workflow-document-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch48-workflow-document-boundary-ok "
          "(%d workflow, %d document surface, none allowed)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
