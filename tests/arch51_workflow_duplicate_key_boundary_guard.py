#!/usr/bin/env python3
"""arch-51: workflow duplicate-key boundary guard.

arch-22..50 pinned what the workflow declares, its document,
encoding and line shape -- arch-50 closed the blank-line /
odd-indent gap arch-49 named, so that candidate is done.
Unpinned: a key declared twice in one mapping. Specific
duplicates are caught where a guard counts its own key
(name: arch-36, on: arch-35, timeout-minutes: arch-28), but
a second runs-on:, steps:, with:, path: or branches: in the
same mapping is judged by nobody as a pair: the YAML parser
resolves a duplicate key by keeping one value (GitHub keeps
the last), while first-match and count-based guard regexes
can judge the other -- executed and judged nodes diverge
with both readings looking canonical. Quoting does not save
it: 'name': and name: are one key to the parser, different
text to a regex, and {a: 1, a: 2} hides the pair in flow.

Contract over .github/workflows/*: no mapping -- block or
flow, any level, any sequence item -- declares the same key
twice, compared after unquoting; the same key under
different parents or in different items stays legal, as do
key-shaped block-scalar lines (data) and comments. A genuine
need names itself here, same commit, with the guards taught
which value wins. Today ci.yml declares every key once per
mapping. Workflow and step floors stop vacuous passes.
Limits: exact key text after unquoting only -- case
variants and YAML 1.1 boolean spellings (true:/on:) stay
distinct, anchors/merge keys stay arch-46's, and a shell
brace group shaped like a flow mapping in run: fails
closed. Controls first, arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
KEY = re.compile(r"^( *)(- )?([A-Za-z0-9_.-]+|'[^']*'"
                 r"|\"(?:[^\"\\]|\\.)*\"):(?: +(.*))?$")
BLOCK = re.compile(r"^[|>][+-]?[0-9]?(?:\s+#.*)?$")
EXPR = re.compile(r"\$\{\{.*?\}\}")

def unquote(key):
    if key.startswith("'"): return key[1:-1].replace("''", "'")
    if key.startswith('"'):
        return key[1:-1].replace('\\"', '"').replace("\\\\", "\\")
    return key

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

def flow_duplicates(line):
    """Duplicate keys inside any {...} on the line."""
    line = EXPR.sub("", strip_comment(line))
    dups, stack, quote = [], [], ""
    def finish(frame):
        entry, seen, depth, q = frame[0], frame[1], 0, ""
        for i, ch in enumerate(entry):
            if q:
                q = "" if ch == q else q
            elif ch in "'\"":
                q = ch
            elif ch in "[{": depth += 1
            elif ch in "]}": depth -= 1
            elif ch == ":" and not depth:
                key = unquote(entry[:i].strip())
                if key in seen: dups.append(key)
                seen.add(key)
                return
    for ch in line:
        if quote or ch in "'\"":
            quote = "" if ch == quote else (quote or ch)
            if stack: stack[-1][0] += ch
        elif ch == "{":
            stack.append(["", set()])
        elif ch == "}":
            if stack:
                finish(stack.pop())
                if stack:
                    stack[-1][0] += "x"
        elif ch == "," and stack:
            finish(stack[-1]); stack[-1][0] = ""
        elif stack:
            stack[-1][0] += ch
    return dups

def check(files):
    """files: {path: text}. Returns (problems, keys)."""
    problems, keys = [], 0
    if not files:
        problems.append("no workflow files -- the duplicate-key "
                        "boundary is pinned over nothing")
    for path in sorted(files):
        lines = files[path].splitlines()
        if not any(STEP.match(line) for line in lines):
            problems.append("%s: no uses:/run: step" % path)
        stack, block_indent = [], None  # stack: [column, {key: line}]
        for number, raw in enumerate(lines, 1):
            line = strip_comment(raw)
            if not line.strip(): continue
            indent = len(line) - len(line.lstrip(" "))
            if block_indent is not None:
                if indent > block_indent: continue
                block_indent = None
            for dup in flow_duplicates(raw):
                problems.append("%s:%d: flow key %r declared twice "
                                "in one mapping; name the need here, "
                                "same commit" % (path, number, dup))
            match = KEY.match(line)
            if not match:
                if line.lstrip().startswith("- "):
                    stack = [f for f in stack if f[0] <= indent]
                continue
            column = indent + (2 if match.group(2) else 0)
            # A new sequence item starts a fresh mapping.
            limit = indent if match.group(2) else column
            stack = [f for f in stack if f[0] <= limit]
            if not stack or stack[-1][0] < column:
                stack.append([column, {}])
            key, seen = unquote(match.group(3)), stack[-1][1]
            keys += 1
            if key in seen:
                problems.append(
                    "%s:%d: key %r already declared at line %d in "
                    "the same mapping; the parser keeps one value, "
                    "the guards may judge the other -- name the "
                    "need here, same commit"
                    % (path, number, key, seen[key]))
            else: seen[key] = number
            if match.group(4) and BLOCK.match(match.group(4)):
                block_indent = column
    return problems, keys

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\non:\n  push:\njobs:\n  c:\n"
            "    runs-on: ubuntu-latest\n    steps:\n"
            "      - uses: actions/checkout@v4\n"
            "        with:\n          path: src\n"
            "      - uses: actions/upload-artifact@v4\n"
            "        with:\n          name: teamchat-binaries\n"
            "          path: |\n            name: not-a-key\n"
            "            name: still-data\n"
            "      - run: echo ${{ a ? b : c }}\n")
    def wf(body): return {".github/workflows/ci.yml": body}
    cases = [
        ("exact", wf(good), False),
        ("comment key", wf("# name: prose\n" + good), False),
        ("flow distinct", wf(good + "x: {a: {k: 1}, b: {k: 2}}\n"), False),
        ("duplicate top", wf(good + "name: Again\n"), True),
        ("duplicate quoted", wf(good + "'name': Again\n"), True),
        ("duplicate nested", wf(good.replace(
            "    steps:", "    runs-on: windows-latest\n    steps:")), True),
        ("duplicate in step", wf(good.replace(
            "        with:\n          path: src",
            "        uses: actions/checkout@v4")), True),
        ("duplicate in with", wf(good.replace(
            "          path: src",
            "          path: src\n          path: other")), True),
        ("duplicate flow", wf(good + "x: {a: 1, a: 2}\n"), True),
        ("duplicate flow quoted", wf(good + "x: {a: 1, 'a': 2}\n"), True),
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
        print("arch51-workflow-duplicate-key-boundary FAIL: %s" % failure)
    if failures: return 1
    print("arch51-workflow-duplicate-key-boundary-ok "
          "(%d workflow, %d keys judged, no mapping declares a "
          "key twice)" % (len(files), keys))
    return 0

if __name__ == "__main__":
    sys.exit(main())
