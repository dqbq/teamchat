#!/usr/bin/env python3
"""arch-36: workflow identity boundary guard.

arch-22..35 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets, injection,
runner, time, failure masking, if: skipping, env-file
state, artifacts, concurrency and trigger coverage -- but
nothing pins the workflow's IDENTITY. ci.yml declares
name: CI with sole job c, so the status check that reports
on every push/PR is "CI / c": the exact string a required-
check rule, a merge gate or a human scanning a PR keys on.
Rename name:, rename or add a job, add a job-level name:
override (which replaces the job id in the check name), or
drop in a second workflow file and that check silently
never reports again -- green by absence one level above
arch-35's triggers -- or an unreviewed new check appears
beside it. Every other guard stays green through all of
that: each pins what CI does, not what it is called.

Contract over .github/workflows/*: exactly one workflow
file, .github/workflows/ci.yml; exactly one top-level
name: with value CI; exactly one top-level jobs: block
mapping whose sole job key is c; no name: key at job level
(indent 4 inside jobs:) overriding the check name. A
genuine rename or second workflow names itself here, same
commit. Comments stripped quote-aware; step floor stops
vacuous passes. Limit: declared, not measured -- branch
protection lives outside the repo. Controls first."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
ONLY = ".github/workflows/ci.yml"
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
KEY = re.compile(r"^([ ]*)['\"]?([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")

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

def unquote(value):
    """CI == 'CI' == "CI"; inner blanks stay significant."""
    value = value.strip()
    if len(value) >= 2 and value[0] == value[-1] \
            and value[0] in "'\"":
        return value[1:-1]
    return value

def block_after(lines, num):
    """Lines after 1-based num until the next top-level key."""
    block = []
    for sub in lines[num:]:
        if sub.strip() and not sub.startswith(" "):
            break
        block.append(sub)
    return block

def check_jobs(path, num, value, block):
    if value.strip():
        return ["%s:%d: jobs: must be a block mapping, not %r"
                % (path, num, value.strip())]
    jobs, overrides = [], []
    for off, line in enumerate(block, 1):
        match = KEY.match(line)
        if not match:
            continue
        if len(match.group(1)) == 2:
            jobs.append(match.group(2))
        elif len(match.group(1)) == 4 \
                and match.group(2) == "name":
            overrides.append(num + off)
    problems = []
    if jobs != ["c"]:
        problems.append("%s:%d: jobs must be exactly [c], got "
                        "%r -- the check is 'CI / c'; a renamed "
                        "or added job renames/adds the check"
                        % (path, num, jobs))
    for at in overrides:
        problems.append("%s:%d: job-level name: overrides the "
                        "job id in the check name" % (path, at))
    return problems

def check(files):
    """files: {path: text}. Returns (problems, name count)."""
    problems = []
    if sorted(files) != [ONLY]:
        problems.append("workflows must be exactly [%s], got %r "
                        "-- a second workflow is a second, "
                        "unreviewed check identity"
                        % (ONLY, sorted(files)))
    total = 0
    for path in sorted(files):
        lines = [strip_comment(l)
                 for l in files[path].splitlines()]
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        names = jobs = 0
        for num, line in enumerate(lines, 1):
            match = KEY.match(line)
            if not match or len(match.group(1)) != 0:
                continue
            if match.group(2) == "name":
                names += 1
                if unquote(match.group(3)) != "CI":
                    problems.append(
                        "%s:%d: workflow name must be CI, got "
                        "%r -- renaming it renames every check"
                        % (path, num, match.group(3)))
            elif match.group(2) == "jobs":
                jobs += 1
                problems.extend(check_jobs(
                    path, num, match.group(3),
                    block_after(lines, num)))
        total += names
        if names != 1:
            problems.append("%s: exactly one top-level name:, "
                            "got %d" % (path, names))
        if jobs != 1:
            problems.append("%s: exactly one top-level jobs:, "
                            "got %d" % (path, jobs))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\njobs:\n  c:\n    steps:\n"
            "      - run: sh run.sh\n")
    def wf(body, path=ONLY):
        return {path: body}
    cases = [
        ("exact", wf(good), False),
        ("comment", wf("# name: Other\n" + good), False),
        ("quoted", wf(good.replace("name: CI", "name: 'CI'")),
         False),
        ("step name ok", wf(good +
            "      - name: labelled\n"
            "        run: true\n"), False),
        ("renamed", wf(good.replace("name: CI", "name: Build")),
         True),
        ("no name", wf(good.replace("name: CI\n", "")), True),
        ("duplicate name", wf("name: CI\n" + good), True),
        ("job renamed", wf(good.replace("  c:\n", "  build:\n")),
         True),
        ("job added", wf(good + "  extra:\n    steps:\n"
                          "      - run: true\n"), True),
        ("job name override", wf(good.replace(
            "  c:\n", "  c:\n    name: Pretty\n")), True),
        ("no jobs", wf("name: CI\n"), True),
        ("jobs flow", wf("name: CI\njobs: {c: {}}\n"), True),
        ("second workflow", {ONLY: good,
                             ".github/workflows/x.yml": good},
         True),
        ("wrong file", wf(good, ".github/workflows/build.yml"),
         True),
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
             for pat in PATTERNS for p in sorted(ROOT.glob(pat))
             if p.is_file()}
    problems, found = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch36-workflow-identity-boundary FAIL: %s"
              % failure)
    if failures:
        return 1
    print("arch36-workflow-identity-boundary-ok "
          "(%d workflow, %d name:, check is 'CI / c')"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
