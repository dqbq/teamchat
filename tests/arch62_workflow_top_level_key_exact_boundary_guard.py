#!/usr/bin/env python3
"""arch-62: workflow top-level-key-exact boundary guard.

arch-61 made the action refs exact, but the top-level
key set itself is only judged key by key: arch-36 pins
name:, arch-58 permissions:, arch-35/53 on:, arch-34
concurrency: and arch-36 the sole job under jobs:, and
arch-37/41/43 ban defaults:/run-name:/workflow env:.
An unknown or future top-level key nobody reviewed --
or a duplicated, missing or reordered known key whose
own guard reads first-match -- passes every exact
guard while GitHub adopts that surface in the one
judge this project trusts. Exact twin of arch-58..61,
one level up at the document's own key inventory.

Contract over .github/workflows/*: the top-level
(indent-0) keys, in file order, are exactly name,
permissions, on, concurrency, jobs, each once (quoted
ok); name: carries an inline scalar and the other
four are bare block mappings (no flow/scalar value).
Any other indent-0 line fails closed. Comments
stripped quote-aware; jobs/steps floors stop vacuous
passes. Limit: declared, not measured -- values under
each key stay their own guards' contract, and a
genuine new top-level key names itself here, same
commit. Controls first, arch-18 cap (200/9000).
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
TOP = re.compile(r"^['\"]?([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")
EXACT = ["name", "permissions", "on", "concurrency", "jobs"]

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
    """files: {path: text}. Returns (problems, key count)."""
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
            if not line or line[0] in " \t":
                continue
            match = TOP.match(line)
            if not match:
                problems.append(
                    "%s:%d: top-level line is not a plain "
                    "key: mapping entry: %r" % (path, num, line))
                continue
            key, value = match.group(1), match.group(2).strip()
            found.append(key)
            if key == "name" and not value:
                problems.append(
                    "%s:%d: name: must carry its inline "
                    "scalar" % (path, num))
            if key in EXACT[1:] and value:
                problems.append(
                    "%s:%d: %s: must be a bare block "
                    "mapping, not flow/scalar %r"
                    % (path, num, key, value))
        total += len(found)
        if found != EXACT:
            problems.append(
                "%s: top-level keys must be exactly %r in "
                "order, got %r -- no unknown, duplicated, "
                "missing or reordered key the reviewed "
                "workflow never assumed"
                % (path, EXACT, found))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    top = ("name: CI\npermissions:\n  contents: read\n"
           "on:\n  push:\nconcurrency:\n  group: ci\n"
           "jobs:\n  c:\n    steps:\n"
           "      - run: sh run.sh\n")
    def wf(text):
        return {"ci.yml": text}
    cases = [
        ("exact", wf(top), False),
        ("quoted", wf(top.replace("name:", "'name':")
                      .replace("on:", '"on":')), False),
        ("comment", wf("# future: x\n" + top), False),
        ("unknown key", wf(top + "future: x\n"), True),
        ("run-name", wf(top.replace(
            "jobs:", "run-name: x\njobs:")), True),
        ("missing concurrency", wf(top.replace(
            "concurrency:\n  group: ci\n", "")), True),
        ("duplicate jobs", wf(top + "jobs:\n  d:\n"), True),
        ("reordered", wf(top.replace(
            "name: CI\npermissions:",
            "permissions:\n  contents: read\nname: CI\n#")
            .replace("  contents: read\non:", "on:")), True),
        ("renamed", wf(top.replace("concurrency:",
                                   "concurrancy:")), True),
        ("flow on", wf(top.replace("on:\n  push:\n",
                                   "on: [push]\n")), True),
        ("scalar jobs", wf(top.replace("jobs:\n",
                                       "jobs: {}\n")), True),
        ("bare name", wf(top.replace("name: CI\n",
                                     "name:\n")), True),
        ("flow document", wf("{name: CI}\n" + top), True),
        ("no jobs", wf(top.replace("jobs:\n  c:\n",
                                   "jobz:\n  c:\n")), True),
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
    problems, keys = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    for failure in failures:
        print("arch62-workflow-top-level-key-exact-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch62-workflow-top-level-key-exact-boundary-ok "
          "(%d workflows, %d top-level keys, exactly name/"
          "permissions/on/concurrency/jobs)"
          % (len(files), keys))
    return 0


if __name__ == "__main__":
    sys.exit(main())
