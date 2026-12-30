#!/usr/bin/env python3
"""arch-54: workflow action-identity boundary guard.

arch-53 pinned which events fire the workflow, but
not WHOSE code runs once it fires. arch-22 pins the
ref of every uses: (vN or SHA), arch-44/32 ban the
cache/download-artifact identities, arch-45 bans
local/reusable delegation -- yet any other direct
action passes all of them: evil/tool@v1,
actions/setup-python@v5 without a cache input, or
docker://image@sha256:<digest> (arch-22's digest
form) runs third-party code inside the one judge
this project trusts, beside the checked-out tree.
A pinned ref proves which revision runs, never that it should run.

Contract over .github/workflows/*: every uses:
value's identity -- the part before @, spelled
canonically -- is exactly actions/checkout or
actions/upload-artifact, each exactly once per
workflow (today's ci.yml pair). The ref itself
stays arch-22's call; with: inputs stay with
arch-24/32/33. A genuine new action names itself
in ALLOWED here, same commit, with its supply-
chain reach reviewed. Quoted/flow/quoted-key
forms count; comments, echo data and block-scalar
data are not steps and stay legal. Workflow and
step floors stop vacuous passes. Controls first, arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
ALLOWED = ("actions/checkout", "actions/upload-artifact")
USES_LINE = re.compile(
    r"^[ ]*(?:-[ ]+)?['\"]?uses['\"]?[ ]*:[ ]*(.*)$")
USES_FLOW = re.compile(
    r"[{,][ ]*['\"]?uses['\"]?[ ]*:[ ]*([^,}]+)")
KEY = re.compile(r"^( *)(- )?('[^']*'|\"(?:[^\"\\]|\\.)*\""
                 r"|[^\s:#\[\]{},]+):(?: +(.*))?$")
BLOCK = re.compile(r"^[|>][+-]?[0-9]?$")

def strip_comment(line):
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

def identity(value):
    """Action identity of a uses: value, ref dropped."""
    value = value.strip()
    if value[:1] in ("'", '"'):
        end = value.find(value[0], 1)
        token = value[1:end] if end > 0 else value[1:]
    else:
        token = value.split()[0] if value.split() else ""
    token = token.rstrip(",}")
    return token.rsplit("@", 1)[0] if "@" in token else token

def check(files):
    """files: {path: text}. Returns (problems, judged)."""
    problems, total = [], 0
    if not files:
        problems.append("no workflow files -- the action-"
                        "identity boundary is pinned over "
                        "nothing")
    for path in sorted(files):
        lines = files[path].splitlines()
        if not any(STEP.match(strip_comment(l)) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        counts = {name: 0 for name in ALLOWED}
        block_indent = None
        for number, raw in enumerate(lines, 1):
            line = strip_comment(raw)
            if not line.strip(): continue
            indent = len(line) - len(line.lstrip(" "))
            if block_indent is not None:
                if indent > block_indent: continue
                block_indent = None
            match = USES_LINE.match(line)
            values = [match.group(1)] if match else \
                USES_FLOW.findall(line) if "{" in line else []
            for value in values:
                total += 1
                name = identity(value)
                if name in counts:
                    counts[name] += 1
                else:
                    problems.append(
                        "%s:%d: uses: %r is not an allowed "
                        "action identity; third-party code "
                        "enters the judge only when named "
                        "in ALLOWED here, same commit"
                        % (path, number, name))
            key = KEY.match(line)
            if key and key.group(4) and BLOCK.match(key.group(4)):
                block_indent = indent + (2 if key.group(2) else 0)
        for name in ALLOWED:
            if counts[name] != 1:
                problems.append(
                    "%s: %d %s steps, exactly one required"
                    % (path, counts[name], name))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\njobs:\n  c:\n"
            "    runs-on: ubuntu-latest\n    steps:\n"
            "      - uses: actions/checkout@v4\n"
            "      - run: sh run.sh\n"
            "      - uses: actions/upload-artifact@v4\n")
    def wf(body): return {".github/workflows/ci.yml": body}
    def step(extra): return wf(good + extra)
    cases = [
        ("exact", wf(good), False),
        ("quoted value", wf(good.replace(
            "actions/checkout@v4", "'actions/checkout@v4'")),
         False),
        ("comment", wf("# - uses: evil/tool@v1\n" + good),
         False),
        ("echo data", wf(good.replace(
            "sh run.sh", "echo uses: evil/tool@v1")), False),
        ("block data", wf(good + "x: |\n"
                          "  - uses: evil/tool@v1\n"), False),
        ("third party", step(
            "      - uses: evil/tool@v1\n"), True),
        ("setup action", step(
            "      - uses: actions/setup-python@v5\n"), True),
        ("docker action", step(
            "      - uses: docker://alpine@sha256:"
            + "a" * 64 + "\n"), True),
        ("local action", step(
            "      - uses: ./local-action\n"), True),
        ("subpath", wf(good.replace(
            "actions/checkout@v4",
            "actions/checkout/sub@v4")), True),
        ("case variant", wf(good.replace(
            "actions/checkout@v4", "Actions/Checkout@v4")),
         True),
        ("trailing slash", wf(good.replace(
            "actions/checkout@v4", "actions/checkout/@v4")),
         True),
        ("flow third party", step(
            "      - {uses: evil/tool@v1}\n"), True),
        ("quoted key", step(
            "      - 'uses': evil/tool@v1\n"), True),
        ("expression", step(
            "      - uses: ${{ matrix.action }}\n"), True),
        ("empty uses", step("      - uses:\n"), True),
        ("duplicate checkout", step(
            "      - uses: actions/checkout@v4\n"), True),
        ("missing upload", wf(good.replace(
            "      - uses: actions/upload-artifact@v4\n",
            "")), True),
        ("missing checkout", wf(good.replace(
            "      - uses: actions/checkout@v4\n", "")), True),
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
        print("arch54-workflow-action-identity-boundary "
              "FAIL: %s" % failure)
    if failures: return 1
    print("arch54-workflow-action-identity-boundary-ok "
          "(%d workflow, %d action identities judged, "
          "checkout + upload-artifact exactly once each)"
          % (len(files), judged))
    return 0

if __name__ == "__main__":
    sys.exit(main())
