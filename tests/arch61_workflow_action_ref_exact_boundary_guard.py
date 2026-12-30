#!/usr/bin/env python3
"""arch-61: workflow action-ref-exact boundary guard.

arch-60 made the timeout exact, but the action refs are
only bounded, not exact: arch-22 allows any vN[.N[.N]]
tag or 40-hex SHA and arch-54 pins only the identity
before @. So actions/checkout@v5 (or @v3, or a SHA of
unreviewed code) and actions/upload-artifact@v5 pass
every guard while swapping the judged tree's fetcher
and the shipped binaries' uploader for a major version
nobody reviewed: new inputs, defaults and runtime land
in the one judge this project trusts, unannounced.
Exact twin of arch-58/59/60, at whose code runs.

Contract over .github/workflows/*: the uses: values,
in file order, are exactly actions/checkout@v4 then
actions/upload-artifact@v4, each once (quoted ok).
Flow, expression, anchored, duplicate, missing and
extra uses: forms count and fail unless exact.
Comments stripped quote-aware; jobs/steps floors stop
vacuous passes. Limit: declared, not measured -- v4
is still a mutable upstream tag (arch-22's named
limit), and a key-shaped line inside a run: block
scalar fails closed; a genuine ref bump names itself
here, same commit. Controls first, arch-18 cap
(200 lines / 9000 bytes).
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
USES = re.compile(r"^([ ]*)(-[ ]+)?['\"]?uses['\"]?[ ]*:[ ]*(.*)$")
FLOW = re.compile(r"[{,][ ]*['\"]?uses['\"]?[ ]*:[ ]*([^,}]+)")
EXACT = ["actions/checkout@v4", "actions/upload-artifact@v4"]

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

def check(files, min_workflows=0):
    """files: {path: text}. Returns (problems, uses count)."""
    problems, total = [], 0
    if len(files) < min_workflows:
        problems.append("%d workflows, floor %d"
                        % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        if not any(JOBS.match(l) for l in lines):
            problems.append("%s: no jobs: mapping" % path)
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        found = []
        for num, line in enumerate(lines, 1):
            match = USES.match(line)
            if match:
                value = match.group(3).strip().strip("'\"")
                if not match.group(2):
                    problems.append(
                        "%s:%d: uses: must be a step item "
                        "(dash), not job/top level" % (path, num))
                found.append(value)
            else:
                for flow in FLOW.finditer(line):
                    problems.append(
                        "%s:%d: flow uses: is not the exact "
                        "step scalar" % (path, num))
                    found.append(flow.group(1).strip()
                                 .strip("'\""))
        total += len(found)
        if found != EXACT:
            problems.append(
                "%s: uses: refs must be exactly %r in order, "
                "got %r -- no other major, SHA, expression "
                "or anchor the reviewed v4 pair never assumed"
                % (path, EXACT, found))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    def wf(steps):
        return {"ci.yml": "name: CI\njobs:\n  c:\n"
                "    steps:\n" + steps}
    co = "      - uses: actions/checkout@v4\n"
    up = "      - uses: actions/upload-artifact@v4\n"
    run = "      - run: sh run.sh\n"
    cases = [
        ("exact", wf(co + run + up), False),
        ("quoted", wf("      - 'uses': "
                      "'actions/checkout@v4'\n" + run + up),
         False),
        ("comment", wf("      # - uses: actions/checkout@v5\n"
                       + co + run + up), False),
        ("missing upload", wf(co + run), True),
        ("missing both", wf(run), True),
        ("duplicate", wf(co + co + run + up), True),
        ("checkout v5", wf(co.replace("@v4", "@v5") + run + up),
         True),
        ("upload v3", wf(co + run + up.replace("@v4", "@v3")),
         True),
        ("point release", wf(co.replace("@v4", "@v4.2.2")
                             + run + up), True),
        ("sha", wf(co.replace("@v4", "@" + "a" * 40)
                   + run + up), True),
        ("branch", wf(co.replace("@v4", "@main") + run + up),
         True),
        ("no ref", wf(co.replace("@v4", "") + run + up), True),
        ("expression", wf("      - uses: ${{ vars.a }}\n"
                          + run + up), True),
        ("anchored", wf("      - uses: &a "
                        "actions/checkout@v4\n" + run + up),
         True),
        ("swapped", wf(up + run + co), True),
        ("extra action", wf(co + run + up.replace(
            "upload-artifact", "cache")), True),
        ("job-level", {"ci.yml": "name: CI\njobs:\n  c:\n"
                       "    uses: actions/checkout@v4\n"
                       "    steps:\n" + run + up}, True),
        ("flow step", wf("      - {uses: "
                         "actions/checkout@v4}\n" + run + up),
         True),
        ("no jobs", {"ci.yml": "name: CI\n" + co + up}, True),
        ("floor", {}, True),
    ]
    failures = []
    for name, files, expect in cases:
        problems, _ = check(files, 1 if name == "floor" else 0)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append("synthetic %r wrongly flagged: %s"
                            % (name, problems))
    return failures

def main():
    failures = synthetic_controls()
    files = {p.relative_to(ROOT).as_posix(): p.read_text(errors="ignore")
             for pat in PATTERNS for p in sorted(ROOT.glob(pat))
             if p.is_file()}
    problems, uses = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    for failure in failures:
        print("arch61-workflow-action-ref-exact-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch61-workflow-action-ref-exact-boundary-ok "
          "(%d workflows, %d uses refs, exactly checkout@v4 "
          "+ upload-artifact@v4)" % (len(files), uses))
    return 0


if __name__ == "__main__":
    sys.exit(main())
