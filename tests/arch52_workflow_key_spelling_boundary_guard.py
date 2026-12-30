#!/usr/bin/env python3
"""arch-52: workflow key-spelling boundary guard.

arch-22..51 pinned what the workflow declares, down to
duplicate keys, but arch-51 named its limit: exact key
text after unquoting only -- case variants and YAML 1.1
boolean spellings stay distinct. No guard judges the
spelling of a key itself. A quoted 'runs-on': or
"runs-on": is matched by some guard regexes and missed
by others; Runs-On: / RUNS-ON: is a different key to
GitHub and to every lowercase regex; true: / yes: /
off: / y: / n: resolve as booleans under YAML 1.1
scalar resolution (true is the spelling on: collapses
to), null: / ~: / 1: are non-string keys, and an
escaped "runs\\u002don": decodes to a key no literal
regex ever sees. Judged key and executed key diverge
in spelling, silently.

Contract over .github/workflows/*: every mapping key,
block or flow, any level, is plain canonical lowercase
[a-z][a-z0-9_-]* -- no quoted, case-variant, dotted,
numeric, null or escaped key, and no boolean spelling
(true/false/yes/no/y/n/off) as a key; the one boolean
spelling GitHub requires, plain on: at column zero,
stays legal, nested or flow on: does not. A genuine
need (say an uppercase env: name) names itself here,
same commit, with the guards taught that spelling.
Today ci.yml keys are all canonical. Values, quoted
scalars, block-scalar data, comments and expressions
stay legal. Workflow and step floors stop vacuous
passes. Limits: key spelling only -- what a canonical
key declares stays arch-22..51's, and a shell brace
group shaped like a flow mapping in run: fails closed.
Controls first, arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
KEY = re.compile(r"^( *)(- )?('[^']*'|\"(?:[^\"\\]|\\.)*\""
                 r"|[^\s:#\[\]{},]+):(?: +(.*))?$")
BLOCK = re.compile(r"^[|>][+-]?[0-9]?$")
EXPR = re.compile(r"\$\{\{.*?\}\}")
CANON = re.compile(r"^[a-z][a-z0-9_-]*$")
BOOLEAN = {"true", "false", "yes", "no", "y", "n", "off",
           "null"}

def strip_comment(line):
    quote = ""
    for i, ch in enumerate(line):
        if quote:
            quote = "" if ch == quote else quote
        elif ch in "'\"":
            quote = ch
        elif ch == "#" and i and line[i - 1] in " \t":
            return line[:i].rstrip()
    return line

def spelling_problem(key, top_on):
    if key == "on" and top_on:
        return ""
    if key in BOOLEAN or key == "on":
        return "boolean/null spelling %r as a key" % key
    if not CANON.match(key):
        return "non-canonical key spelling %r" % key
    return ""

def flow_keys(line):
    """Keys declared inside any {...} on the line."""
    line = EXPR.sub("", strip_comment(line))
    keys, stack, quote = [], [], ""
    def finish(frame):
        entry, depth, q = frame, 0, ""
        for i, ch in enumerate(entry):
            if q:
                q = "" if ch == q else q
            elif ch in "'\"":
                q = ch
            elif ch in "[{": depth += 1
            elif ch in "]}": depth -= 1
            elif ch == ":" and not depth:
                keys.append(entry[:i].strip())
                return
    for ch in line:
        if quote or ch in "'\"":
            quote = "" if ch == quote else (quote or ch)
            if stack: stack[-1] += ch
        elif ch == "{":
            stack.append("")
        elif ch == "}":
            if stack:
                finish(stack.pop())
                if stack: stack[-1] += "x"
        elif ch == "," and stack:
            finish(stack[-1]); stack[-1] = ""
        elif stack:
            stack[-1] += ch
    return keys

def check(files):
    """files: {path: text}. Returns (problems, keys)."""
    problems, keys = [], 0
    if not files:
        problems.append("no workflow files -- the key-spelling "
                        "boundary is pinned over nothing")
    for path in sorted(files):
        lines = files[path].splitlines()
        if not any(STEP.match(line) for line in lines):
            problems.append("%s: no uses:/run: step" % path)
        block_indent = None
        for number, raw in enumerate(lines, 1):
            line = strip_comment(raw)
            if not line.strip(): continue
            indent = len(line) - len(line.lstrip(" "))
            if block_indent is not None:
                if indent > block_indent: continue
                block_indent = None
            for key in flow_keys(raw):
                keys += 1
                problem = spelling_problem(key, False)
                if problem:
                    problems.append(
                        "%s:%d: flow %s; name the need here, "
                        "same commit" % (path, number, problem))
            match = KEY.match(line)
            if not match: continue
            keys += 1
            top_on = indent == 0 and not match.group(2)
            problem = spelling_problem(match.group(3), top_on)
            if problem:
                problems.append(
                    "%s:%d: %s; the parser and the guard "
                    "regexes may judge different keys -- "
                    "name the need here, same commit"
                    % (path, number, problem))
            if match.group(4) and BLOCK.match(match.group(4)):
                block_indent = indent + (2 if match.group(2) else 0)
    return problems, keys

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: 'CI'\non:\n  push:\njobs:\n  c:\n"
            "    runs-on: ubuntu-latest\n    steps:\n"
            "      - uses: actions/checkout@v4\n"
            "        with:\n          path: |\n"
            "            Name: data\n            true: data\n"
            "      - run: echo ${{ a ? b : c }}\n")
    def wf(body): return {".github/workflows/ci.yml": body}
    cases = [
        ("exact", wf(good), False),
        ("comment key", wf("# Name: prose\n" + good), False),
        ("flow canonical", wf(good + "x: {a: 1, b-c: 2}\n"), False),
        ("quoted single", wf(good + "'name': Again\n"), True),
        ("quoted double", wf(good + '"name": Again\n'), True),
        ("escaped", wf(good + '"runs\\u002don": x\n'), True),
        ("case variant", wf(good.replace(
            "runs-on:", "Runs-On:")), True),
        ("uppercase env", wf(good + "env:\n  FOO: bar\n"), True),
        ("boolean true", wf(good.replace("on:", "true:")), True),
        ("boolean yes", wf(good + "yes: x\n"), True),
        ("boolean off", wf(good + "off: x\n"), True),
        ("null key", wf(good + "null: x\n"), True),
        ("tilde key", wf(good + "~: x\n"), True),
        ("numeric key", wf(good + "1: x\n"), True),
        ("dotted key", wf(good + "runs.on: x\n"), True),
        ("nested on", wf(good + "env:\n  on: x\n"), True),
        ("flow quoted", wf(good + "x: {'a': 1}\n"), True),
        ("flow case", wf(good + "x: {A: 1}\n"), True),
        ("flow boolean", wf(good + "x: {true: 1}\n"), True),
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
    files = {p.relative_to(ROOT).as_posix(): p.read_text(errors="ignore")
             for pat in PATTERNS
             for p in sorted(ROOT.glob(pat)) if p.is_file()}
    problems, keys = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch52-workflow-key-spelling-boundary FAIL: %s" % failure)
    if failures: return 1
    print("arch52-workflow-key-spelling-boundary-ok "
          "(%d workflow, %d keys judged, every key plain "
          "canonical lowercase)" % (len(files), keys))
    return 0

if __name__ == "__main__":
    sys.exit(main())
