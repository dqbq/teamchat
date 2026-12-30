#!/usr/bin/env python3
"""arch-49: workflow encoding boundary guard.

arch-22..48 pinned what the workflow declares, down to
the YAML document layer, but arch-48 named its own
limit: "encoding forms (BOM, CRLF, tabs) stay
unpinned". That is the byte layer under every literal
the guards read, and every arch-22..48 guard reads it
as read_text(errors="ignore"): bytes that are not
valid UTF-8 vanish before judging, a UTF-8 BOM stays
glued to the first key so no ^-anchored regex matches
it while GitHub strips the BOM and executes that key,
UTF-16/32 text decodes to NUL-separated noise no
key-shaped regex matches, and a tab is YAML
separation the space-only guard regexes ([ ]*, -[ ]+)
never match -- `-<TAB>uses: x@main` or `uses<TAB>:`
is a step arch-22's pin guard never sees. CRLF/CR,
NEL/LS/PS and NBSP likewise split or pad lines for
the parser in ways splitlines()/rstrip() judge
differently. Judged text and executed node diverge
at the byte layer, silently.

Contract over .github/workflows/*, at the byte level:
printable ASCII plus LF only, LF-terminated -- no
BOM in any encoding, no tab, no CR, no NUL or other
control byte, no DEL, no non-ASCII byte (so no
invalid UTF-8 for errors="ignore" to drop, and no
unicode line-break or space lookalike); a genuine
need (say a non-ASCII run: string) names itself
here, same commit, with the arch guards taught to
decode before judging. Today ci.yml is 610 bytes of
pure ASCII. Workflow and step floors stop vacuous
passes. Limits: bytes only -- what the ASCII declares
stays arch-22..48's, an escaped \\t inside a quoted
scalar is two ASCII bytes and stays legal, and
trailing spaces stay unpinned. Controls first,
arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")

def kind(byte):
    """Name the encoding surface one byte opens."""
    if byte == 9:
        return "tab (YAML separation no space-only " \
               "guard regex matches)"
    if byte == 13:
        return "CR (line break splitlines judges " \
               "differently from the parser)"
    if byte < 32 or byte == 127:
        return "control byte 0x%02x" % byte
    return "non-ASCII byte 0x%02x (BOM, UTF-16/32, " \
           "invalid UTF-8 or unicode lookalike)" % byte

def check(files):
    """files: {path: bytes}. Returns (problems, hits)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the encoding "
                        "boundary is pinned over nothing")
    total = 0
    for path in sorted(files):
        data = files[path]
        seen = {}
        for offset, byte in enumerate(data):
            if byte == 10 or 32 <= byte <= 126:
                continue
            total += 1
            seen.setdefault(kind(byte), offset)
        for name, offset in sorted(seen.items()):
            problems.append(
                "%s: %s at byte %d redefines the bytes "
                "no arch-22..48 guard decodes; name "
                "the need here, same commit"
                % (path, name, offset))
        if not data.endswith(b"\n"):
            total += 1
            problems.append(
                "%s: no final LF -- last line is not "
                "LF-terminated text; name the need "
                "here, same commit" % path)
        text = data.decode("ascii", errors="ignore")
        if not any(STEP.match(line)
                   for line in text.splitlines()):
            problems.append("%s: no uses:/run: step" % path)
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = (b"name: CI\non:\n  push:\n"
            b"jobs:\n  c:\n    runs-on: ubuntu-latest\n"
            b"    steps:\n"
            b"      - uses: actions/checkout@v4\n"
            b"      - run: sh run.sh\n")
    def wf(body):
        return {".github/workflows/ci.yml": body}
    def step(extra):
        return wf(good + extra)
    cases = [
        ("exact", wf(good), False),
        ("escaped tab", step(
            b"      - run: printf 'a\\tb'\n"), False),
        ("quoted glob", step(
            b"      - run: echo '*.md'\n"), False),
        ("utf8 bom", wf(b"\xef\xbb\xbf" + good), True),
        ("utf16le bom", wf(
            b"\xff\xfe" + good.decode().encode("utf-16-le")),
         True),
        ("crlf", wf(good.replace(b"\n", b"\r\n")), True),
        ("lone cr", wf(good.replace(
            b"on:\n", b"on:\r")), True),
        ("tab indent", step(
            b"\t- uses: actions/checkout@main\n"), True),
        ("tab after dash", step(
            b"      -\tuses: actions/checkout@main\n"),
         True),
        ("tab before colon", step(
            b"      - uses\t: actions/checkout@main\n"),
         True),
        ("non-ascii scalar", step(
            "      - run: echo café\n".encode()), True),
        ("invalid utf8", step(
            b"      - run: echo \xff\n"), True),
        ("nul byte", step(
            b"      - run: echo a\x00b\n"), True),
        ("del byte", step(
            b"      - run: echo a\x7fb\n"), True),
        ("nbsp pad", step(
            "      -\u00a0uses: actions/checkout@main\n"
            .encode()), True),
        ("no final lf", wf(good.rstrip(b"\n")), True),
        ("no steps", wf(b"name: CI\njobs:\n  c:\n"), True),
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
    files = {p.relative_to(ROOT).as_posix(): p.read_bytes()
             for pat in PATTERNS
             for p in sorted(ROOT.glob(pat)) if p.is_file()}
    problems, found = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch49-workflow-encoding-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch49-workflow-encoding-boundary-ok "
          "(%d workflow, %d encoding surface, none allowed)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
