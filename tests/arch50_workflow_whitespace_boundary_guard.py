#!/usr/bin/env python3
"""arch-50: workflow whitespace boundary guard.

arch-22..49 pinned what the workflow declares, down
to the byte layer, but arch-49 named its own limit:
"trailing spaces stay unpinned". That is the line
shape under every literal the guards read, and the
guards read it normalised: splitlines(), rstrip()
and [ ]* / -[ ]+ regexes judge a line the YAML
parser does not. A 1- or 3-space indent is valid
YAML nesting that shifts a mapping off the even
2-space columns the block-extraction guards assume,
so a key can sit in a block no guard slices while
GitHub executes it; a trailing space is stripped
from a plain scalar but is data inside the block
scalar (path: |) arch-32 judges, so the uploaded
path and the judged path differ by invisible bytes;
a blank or spaces-only line is ignored by the
parser but ends or pads the blocks several guards
extract line by line; and "-   uses:" / "uses :"
 / "uses:  x" move the key/value columns every
key-shaped regex anchors on. Judged line and
executed node diverge in whitespace, silently.

Contract over .github/workflows/*: canonical line
shape only -- no blank or spaces-only line, no
trailing space, indentation a multiple of two
spaces, a sequence dash followed by exactly one
space, and a mapping colon with no space before it
and exactly one space (or end of line) after it; a
genuine need (say a blank line inside a block
scalar) names itself here, same commit, with the
arch guards taught to judge that shape. Today
ci.yml is 27 such lines, indents 0..12 even.
Workflow and step floors stop vacuous passes.
Limits: whitespace only -- what the line declares
stays arch-22..49's, spaces inside a quoted or
plain scalar value stay legal, and a block-scalar
content line shaped like a key fails closed.
Controls first, arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
DASH = re.compile(r"^[ ]*-( +)\S")
KEY = re.compile(r"^[ ]*(?:- )?(?:[A-Za-z0-9_-]+"
                 r"|'[^']+'|\"[^\"]+\")( *):(.*)$")

def check(files):
    """files: {path: text}. Returns (problems, hits)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the whitespace "
                        "boundary is pinned over nothing")
    total = 0
    for path in sorted(files):
        lines = files[path].splitlines()
        if not any(STEP.match(line) for line in lines):
            problems.append("%s: no uses:/run: step" % path)
        for number, line in enumerate(lines, 1):
            def flag(what):
                problems.append(
                    "%s:%d: %s redefines the line shape "
                    "no arch-22..49 guard judges; name "
                    "the need here, same commit"
                    % (path, number, what))
            if not line.strip():
                total += 1
                flag("blank line")
                continue
            if line[-1] in " \t":
                total += 1
                flag("trailing whitespace")
            indent = len(line) - len(line.lstrip(" "))
            if indent % 2:
                total += 1
                flag("odd indentation (%d spaces)" % indent)
            dash = DASH.match(line)
            if dash and len(dash.group(1)) != 1:
                total += 1
                flag("dash followed by %d spaces"
                     % len(dash.group(1)))
            key = KEY.match(line)
            if key:
                if key.group(1):
                    total += 1
                    flag("space before mapping colon")
                rest = key.group(2)
                if rest and not re.match(r" \S", rest):
                    total += 1
                    flag("mapping colon not followed by "
                         "exactly one space")
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\non:\n  push:\n"
            "jobs:\n  c:\n    runs-on: ubuntu-latest\n"
            "    steps:\n"
            "      - uses: actions/checkout@v4\n"
            "      - run: sh run.sh\n")
    def wf(body):
        return {".github/workflows/ci.yml": body}
    def step(extra):
        return wf(good + extra)
    cases = [
        ("exact", wf(good), False),
        ("quoted colon", step(
            "      - run: echo 'a:  b'\n"), False),
        ("flow value", step(
            "      - run: echo [a, b]\n"), False),
        ("block scalar", wf(good +
            "      - uses: actions/upload-artifact@v4\n"
            "        with:\n"
            "          path: |\n"
            "            teamchat\n"), False),
        ("comment", wf("# ci\n" + good), False),
        ("trailing space", step(
            "      - run: sh run.sh \n"), True),
        ("blank line", wf(good + "\n"), True),
        ("spaces-only line", wf(good + "  \n"), True),
        ("odd nested indent", wf(good.replace(
            "  push:", "   push:")), True),
        ("odd step indent", step(
            "       - run: sh run.sh\n"), True),
        ("dash double space", step(
            "      -  run: sh run.sh\n"), True),
        ("space before colon", step(
            "      - run : sh run.sh\n"), True),
        ("double space after colon", step(
            "      - run:  sh run.sh\n"), True),
        ("no space after colon", step(
            "      - run:sh run.sh\n"), True),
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
        print("arch50-workflow-whitespace-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch50-workflow-whitespace-boundary-ok "
          "(%d workflow, %d whitespace surface, none allowed)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
