#!/usr/bin/env python3
"""arch-56: workflow step-sequence boundary guard.

arch-54 pinned each uses: identity exactly once and
arch-55 pinned the run: commands in order, but neither
pins how the two sets interleave: upload-artifact
before `sh run.sh` (shipping nothing/stale binaries
while the judge runs after), checkout after the apt
line, or checkout last all keep arch-54's set and
arch-55's run order green while the sequence the
verdict depends on -- fetch the triggering tree,
install its one dependency, judge it, then ship the
binaries that judge built -- is broken. Contract over
.github/workflows/*: the step events, in file order,
are exactly uses:actions/checkout, the apt
libsqlite3-dev run:, `sh run.sh`, then
uses:actions/upload-artifact. Inline, quoted,
quoted-key, flow and block-scalar forms count;
comments and other-key block data stay legal. A new
or reordered step names itself in EXPECTED here, same
commit. Limit: a key-shaped uses:/run: under env:/
with: also counts, failing closed. Workflow/step
floors stop vacuous passes. Controls first, cap.
"""
import pathlib, re, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
APT = ("sudo apt-get update -qq && sudo apt-get "
       "install -y -qq libsqlite3-dev")
EXPECTED = ("uses:actions/checkout", "run:" + APT,
            "run:sh run.sh", "uses:actions/upload-artifact")
EVENT = re.compile(r"^([ ]*)(-[ ]+)?['\"]?(uses|run)"
                   r"['\"]?[ ]*:[ ]*(.*)$")
FLOW = re.compile(r"[{,][ ]*['\"]?(uses|run)['\"]?[ ]*:"
                  r"[ ]*([^,}]+)")
KEY = re.compile(r"^( *)(- )?('[^']*'|\"(?:[^\"\\]|\\.)*\""
                 r"|[^\s:#\[\]{},]+):(?: +(.*))?$")
BLOCK = re.compile(r"^[|>][+-]?[0-9]?$")

def strip_comment(line):
    quote, i = None, 0
    while i < len(line):
        ch = line[i]
        if quote:
            if quote == '"' and ch == "\\": i += 1
            elif ch == quote: quote = None
        elif ch in "'\"": quote = ch
        elif ch == "#" and (i == 0 or line[i - 1] in " \t"):
            return line[:i].rstrip()
        i += 1
    return line.rstrip()

def clean(kind, value):
    value = value.strip().strip("'\"")
    if kind == "uses":
        value = value.split("@")[0]
    return kind + ":" + value

def check(files):
    """files: {path: text}. Returns (problems, judged)."""
    problems, total = [], 0
    if not files:
        problems.append("no workflow files -- the step-"
                        "sequence boundary is pinned over "
                        "nothing")
    for path in sorted(files):
        lines = files[path].splitlines()
        if not any(STEP.match(strip_comment(l))
                   for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        found, block = [], None
        for number, raw in enumerate(lines, 1):
            line = strip_comment(raw)
            if not line.strip(): continue
            indent = len(line) - len(line.lstrip(" "))
            if block is not None:
                if indent > block[0]:
                    if block[1] is not None:
                        block[1].append(line.strip())
                    continue
                if block[1] is not None:
                    found.append(clean(block[2],
                                       " ".join(block[1])))
                block = None
            match = EVENT.match(line)
            if match:
                key_indent = indent + (2 if match.group(2)
                                       else 0)
                value = match.group(4).strip()
                if BLOCK.match(value):
                    block = [key_indent, [], match.group(3)]
                else:
                    found.append(clean(match.group(3),
                                       value))
                continue
            for kind, value in (FLOW.findall(line)
                                if "{" in line else []):
                found.append(clean(kind, value))
            key = KEY.match(line)
            if key and key.group(4) \
                    and BLOCK.match(key.group(4)):
                block = [indent + (2 if key.group(2) else 0),
                         None, None]
        if block is not None and block[1] is not None:
            found.append(clean(block[2], " ".join(block[1])))
        total += len(found)
        if tuple(found) != EXPECTED:
            problems.append(
                "%s: step sequence %r is not exactly "
                "checkout, apt install, sh run.sh, upload; "
                "a new/reordered step names itself in "
                "EXPECTED here, same commit"
                % (path, found))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\njobs:\n  c:\n"
            "    runs-on: ubuntu-latest\n    steps:\n"
            "      - uses: actions/checkout@v4\n"
            "      - run: " + APT + "\n"
            "      - run: sh run.sh\n"
            "      - uses: actions/upload-artifact@v4\n")
    co = "      - uses: actions/checkout@v4\n"
    up = "      - uses: actions/upload-artifact@v4\n"
    apt = "      - run: " + APT + "\n"
    judge = "      - run: sh run.sh\n"
    head = good.split("      - uses:")[0]
    def wf(body): return {".github/workflows/ci.yml": body}
    def seq(*steps): return wf(head + "".join(steps))
    cases = [
        ("exact", wf(good), False),
        ("quoted", wf(good.replace("run: sh run.sh",
                                   "run: 'sh run.sh'")), False),
        ("block", wf(good.replace(
            "run: sh run.sh", "run: |\n          sh run.sh")),
         False),
        ("flow", wf(good.replace("- run: sh run.sh",
                                 "- {run: sh run.sh}")), False),
        ("comment", wf("# - uses: evil/tool@v1\n" + good),
         False),
        ("block data", wf(good + "x: |\n"
                          "  - uses: evil/tool@v1\n"), False),
        ("upload first", seq(up, co, apt, judge), True),
        ("upload pre-judge", seq(co, apt, up, judge), True),
        ("checkout after apt", seq(apt, co, judge, up),
         True),
        ("checkout last", seq(apt, judge, up, co), True),
        ("judge first", seq(judge, co, apt, up), True),
        ("missing upload", seq(co, apt, judge), True),
        ("missing checkout", seq(apt, judge, up), True),
        ("extra step", seq(co, apt, judge, up,
                           "      - run: true\n"), True),
        ("flow extra", seq(co, apt, judge, up,
                           "      - {uses: evil/tool@v1}\n"),
         True),
        ("quoted key", seq(co, apt, judge, up,
                           "      - 'run': true\n"), True),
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
    problems, judged = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch56-workflow-step-sequence-boundary "
              "FAIL: %s" % failure)
    if failures: return 1
    print("arch56-workflow-step-sequence-boundary-ok "
          "(%d workflow, %d step events judged, checkout "
          "then apt then sh run.sh then upload exactly)"
          % (len(files), judged))
    return 0

if __name__ == "__main__":
    sys.exit(main())
