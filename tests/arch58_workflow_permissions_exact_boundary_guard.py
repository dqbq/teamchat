#!/usr/bin/env python3
"""arch-58: workflow permissions-exact boundary guard.

arch-57 made the upload block exact, but the token
scope block is only partly judged: arch-23 requires
a top-level permissions: mapping and every scope
value read or none, top-level or job-level. So
actions: read, packages: read, pull-requests: read,
security-events: read, id-token: read or any other
read scope GitHub grows can be added -- or a whole
job-level permissions: override declared -- while
arch-22..57 stay green, widening what a compromised
step can read with the judge's token far past the
contents checkout needs. Exact twin of arch-33/57.

Contract over .github/workflows/*: exactly one
permissions: key per workflow, at top level, a
plain block mapping whose entries are exactly
{contents: read} and no other key at any level,
so the token grants contents read and nothing
else. Flow, scalar, anchored, quoted-key, dash and
job/step-level forms count and fail unless exact.
Comments stripped quote-aware; jobs/steps floors
stop vacuous passes. Limit: declared, not measured
-- a key-shaped line inside a run: block scalar
fails closed, and repo-default token settings stay
outside the repo; a genuine scope need names
itself here, same commit. Controls first, cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
PERM = re.compile(r"^([ ]*)(?:-[ ]+)?['\"]?permissions['\"]?"
                  r"[ ]*:[ ]*(.*)$")
FLOW = re.compile(r"[{,][ ]*['\"]?permissions['\"]?[ ]*:")
KEY = re.compile(r"^([ ]*)['\"]?([A-Za-z0-9_-]+)['\"]?"
                 r"[ ]*:[ ]*(.*)$")
EXACT = [("contents", "read")]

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

def indent_of(line):
    return len(line) - len(line.lstrip(" "))

def check(files, min_workflows=0):
    """files: {path: text}. Returns (problems, perm count)."""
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
            match = PERM.match(line)
            if match:
                found.append((num, match))
            elif FLOW.search(line):
                problems.append("%s:%d: flow permissions: is not "
                                "the exact block" % (path, num))
        total += len(found)
        if len(found) != 1:
            problems.append("%s: exactly one permissions: key, "
                            "got %d" % (path, len(found)))
            continue
        num, match = found[0]
        if len(match.group(1)) != 0 or match.group(2).strip():
            problems.append("%s:%d: permissions: must be a plain "
                            "top-level block, no scalar/flow/"
                            "anchor value, no job/step level"
                            % (path, num))
            continue
        entries = []
        for sub in lines[num:]:
            if sub.strip() and indent_of(sub) == 0:
                break
            if not sub.strip():
                continue
            key = KEY.match(sub)
            if key:
                entries.append((key.group(2),
                                key.group(3).strip().strip("'\"")))
            else:
                entries.append(("entry", sub.strip()))
        if entries != EXACT:
            problems.append("%s:%d: permissions block must be "
                            "exactly {contents: read}, got %r -- "
                            "no other read scope, job override "
                            "or scope GitHub grows unreviewed"
                            % (path, num, entries))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    perm = "permissions:\n  contents: read\n"
    def wf(body):
        return {"ci.yml": "name: CI\n" + body + "jobs:\n  c:\n"
                "    steps:\n      - run: sh run.sh\n"}
    def extra(scope):
        return wf(perm + "  %s: read\n" % scope)
    cases = [
        ("exact", wf(perm), False),
        ("comment", wf("# permissions: write-all\n"
                       "#   actions: read\n" + perm), False),
        ("quoted", wf("'permissions':\n  'contents': 'read'\n"),
         False),
        ("no permissions", wf(""), True),
        ("duplicate", wf(perm + perm), True),
        ("empty block", wf("permissions:\n"), True),
        ("contents none", wf(perm.replace("read", "none")), True),
        ("contents write", wf(perm.replace("read", "write")), True),
        ("scalar read-all", wf("permissions: read-all\n"), True),
        ("flow", wf("permissions: {contents: read}\n"), True),
        ("anchored", wf("permissions: &p\n  contents: read\n"),
         True),
        ("job-level only", {"ci.yml": "name: CI\njobs:\n  c:\n"
                            "    permissions:\n"
                            "      contents: read\n    steps:\n"
                            "      - run: sh run.sh\n"}, True),
        ("top plus job", {"ci.yml": "name: CI\n" + perm +
                          "jobs:\n  c:\n    permissions:\n"
                          "      contents: read\n    steps:\n"
                          "      - run: sh run.sh\n"}, True),
        ("step-level", {"ci.yml": "name: CI\n" + perm +
                        "jobs:\n  c:\n    steps:\n"
                        "      - permissions:\n"
                        "          contents: read\n"
                        "      - run: sh run.sh\n"}, True),
        ("wrong scope", wf("permissions:\n  packages: read\n"),
         True),
        ("no jobs", {"ci.yml": "name: CI\n" + perm}, True),
        ("floor", {}, True),
    ]
    for scope in ["actions", "id-token", "packages",
                  "pull-requests", "security-events"]:
        cases.append((scope + " read", extra(scope), True))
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
    problems, perms = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    for failure in failures:
        print("arch58-workflow-permissions-exact-boundary FAIL: %s"
              % failure)
    if failures:
        return 1
    print("arch58-workflow-permissions-exact-boundary-ok "
          "(%d workflows, %d permissions blocks, contents: "
          "read only)" % (len(files), perms))
    return 0


if __name__ == "__main__":
    sys.exit(main())
