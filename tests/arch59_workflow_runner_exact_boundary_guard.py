#!/usr/bin/env python3
"""arch-59: workflow runner-exact boundary guard.

arch-58 made the token scope exact, but the runner is
only bounded, not exact: arch-27 allows any GitHub-hosted
ubuntu-*/windows-*/macos-* runs-on label. So
runs-on: windows-latest, macos-latest or ubuntu-22.04
passes every guard while the apt-get step, sh run.sh and
the teamchat-binaries artifact all assume ubuntu-latest:
the judged binary silently changes OS/toolchain, or CI
fails for a reason no guard reviewed. Exact twin of
arch-33/57/58, one level down at where the judge runs.

Contract over .github/workflows/*: exactly one runs-on:
key per workflow, at job level (indent four, no dash), a
plain scalar exactly ubuntu-latest (quoted spelling ok).
Flow, block-sequence, group:/labels: mapping, expression,
anchored, duplicate and top/step-level forms count and
fail unless exact. Comments stripped quote-aware;
jobs/steps floors stop vacuous passes. Limit: declared,
not measured -- a key-shaped line inside a run: block
scalar fails closed, and what ubuntu-latest resolves to
stays GitHub's side; a genuine runner change names
itself here, same commit. Controls first, cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
RUNS = re.compile(r"^([ ]*)(-[ ]+)?['\"]?runs-on['\"]?"
                  r"[ ]*:[ ]*(.*)$")
FLOW = re.compile(r"[{,][ ]*['\"]?runs-on['\"]?[ ]*:")
EXACT = "ubuntu-latest"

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
    """files: {path: text}. Returns (problems, runs count)."""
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
            match = RUNS.match(line)
            if match:
                found.append((num, match))
            elif FLOW.search(line):
                problems.append("%s:%d: flow runs-on: is not "
                                "the exact scalar" % (path, num))
        total += len(found)
        if len(found) != 1:
            problems.append("%s: exactly one runs-on: key, "
                            "got %d" % (path, len(found)))
            continue
        num, match = found[0]
        value = match.group(3).strip().strip("'\"")
        if len(match.group(1)) != 4 or match.group(2):
            problems.append("%s:%d: runs-on: must be job-level "
                            "(indent four, no dash), not top, "
                            "step or nested level" % (path, num))
        elif value != EXACT:
            problems.append("%s:%d: runs-on: must be exactly "
                            "%r, got %r -- no other hosted "
                            "label, sequence, group/labels, "
                            "expression or anchor the apt/"
                            "run.sh/artifact steps never "
                            "assumed" % (path, num, EXACT,
                                         match.group(3).strip()))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    def wf(runner):
        return {"ci.yml": "name: CI\njobs:\n  c:\n" + runner +
                "    steps:\n      - run: sh run.sh\n"}
    good = "    runs-on: ubuntu-latest\n"
    cases = [
        ("exact", wf(good), False),
        ("quoted", wf("    'runs-on': 'ubuntu-latest'\n"), False),
        ("comment", wf("    # runs-on: windows-latest\n" + good),
         False),
        ("no runs-on", wf(""), True),
        ("duplicate", wf(good + good), True),
        ("windows", wf(good.replace("ubuntu", "windows")), True),
        ("macos", wf(good.replace("ubuntu", "macos")), True),
        ("pinned ubuntu", wf(good.replace("latest", "22.04")),
         True),
        ("self-hosted", wf(good.replace("ubuntu-latest",
                                        "self-hosted")), True),
        ("flow list", wf("    runs-on: [ubuntu-latest]\n"), True),
        ("block list", wf("    runs-on:\n"
                          "      - ubuntu-latest\n"), True),
        ("group", wf("    runs-on:\n      group: g\n"
                     "      labels: [ubuntu-latest]\n"), True),
        ("expression", wf("    runs-on: ${{ matrix.os }}\n"),
         True),
        ("anchored", wf("    runs-on: &r ubuntu-latest\n"), True),
        ("empty", wf("    runs-on:\n"), True),
        ("top-level", {"ci.yml": "name: CI\n"
                       "runs-on: ubuntu-latest\njobs:\n  c:\n"
                       "    steps:\n      - run: sh run.sh\n"},
         True),
        ("step-level", {"ci.yml": "name: CI\njobs:\n  c:\n"
                        "    steps:\n"
                        "      - runs-on: ubuntu-latest\n"
                        "      - run: sh run.sh\n"}, True),
        ("flow job", {"ci.yml": "name: CI\njobs:\n"
                      "  c: {runs-on: ubuntu-latest}\n"
                      "    steps:\n      - run: sh run.sh\n"},
         True),
        ("no jobs", {"ci.yml": "name: CI\n" + good}, True),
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
    problems, runners = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    for failure in failures:
        print("arch59-workflow-runner-exact-boundary FAIL: %s"
              % failure)
    if failures:
        return 1
    print("arch59-workflow-runner-exact-boundary-ok "
          "(%d workflows, %d runs-on keys, ubuntu-latest "
          "only)" % (len(files), runners))
    return 0


if __name__ == "__main__":
    sys.exit(main())
