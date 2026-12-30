#!/usr/bin/env python3
"""arch-57: workflow upload-input boundary guard.

arch-56 pinned the step sequence, but the last step's
inputs are only partly judged: arch-32 checks the
upload name, path, hidden files and missing-file mode,
and arch-33 made the checkout block exact, yet no
guard inventories the upload block itself. A with:
retention-days: 1 expires teamchat-binaries before
deploy can install them, compression-level: reshapes
the shipped archive, overwrite: replaces an earlier
artifact of the same name, and any other input the
action grows is adopted unreviewed -- all while
arch-22..56 stay green. Egress twin of arch-33.

Contract over .github/workflows/*: exactly one
upload-artifact per workflow, a plain uses: step
whose block is exactly with: {name: teamchat-
binaries, path: | teamchat, teamserver} and no
other key at any level, so the artifact keeps the
action defaults for retention, compression and
overwrite. Comments stripped; jobs/steps floors
stop vacuous passes. Limit: declared, not measured
-- the action's internals and the stored artifact
stay CI/review's job; a genuine input need names
itself here, same commit. Controls first, cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
USES = re.compile(r"^([ ]*)-[ ]+uses['\"]?[ ]*:[ ]*['\"]?([^'\"\s]+)")
KEY = re.compile(r"^([ ]*)([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")
EXACT = [("with", ""), ("name", "teamchat-binaries"),
         ("path", "|"), ("entry", "teamchat"),
         ("entry", "teamserver")]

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

def check_upload(path, num, block):
    """block keys/path entries, in order, exactly EXACT."""
    keys = []
    for line in block:
        if not line.strip():
            continue
        match = KEY.match(line)
        if match:
            keys.append((match.group(2),
                         match.group(3).strip().strip("'\"")))
        else:
            keys.append(("entry", line.strip().strip("'\"")))
    if keys != EXACT:
        return ["%s:%d: upload block must be exactly with: "
                "{name: teamchat-binaries, path: | teamchat, "
                "teamserver}, got %r -- no retention-days/"
                "compression-level/overwrite or other input; "
                "ship the judged binaries at action defaults"
                % (path, num, keys)]
    return []

def check(files, min_workflows=0):
    """files: {path: text}. Returns (problems, upload count)."""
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
        uploads = 0
        for num, line in enumerate(lines, 1):
            if "actions/upload-artifact" not in line:
                continue
            match = USES.match(line)
            if not match or "actions/upload-artifact" not in match.group(2):
                problems.append("%s:%d: upload not plain uses:"
                                % (path, num))
                continue
            uploads += 1
            block = []
            for sub in lines[num:]:
                if sub.strip() and indent_of(sub) <= len(match.group(1)):
                    break
                block.append(sub)
            problems.extend(check_upload(path, num, block))
        total += uploads
        if uploads != 1:
            problems.append("%s: exactly one upload-artifact per "
                            "workflow, got %d" % (path, uploads))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    up = ("      - uses: actions/upload-artifact@v4\n"
          "        with:\n"
          "          name: teamchat-binaries\n"
          "          path: |\n"
          "            teamchat\n"
          "            teamserver\n")
    def wf(body):
        return {"ci.yml": "jobs:\n  c:\n    steps:\n"
                "      - run: sh run.sh\n" + body}
    def extra(key, value):
        return wf(up.replace("          path: |",
                             "          %s: %s\n          path: |"
                             % (key, value)))
    cases = [
        ("exact", wf(up), False),
        ("comment", wf("      # never add retention-days:\n"
                       + up), False),
        ("quoted name", wf(up.replace("teamchat-binaries",
                                      "'teamchat-binaries'")), False),
        ("no upload", wf(""), True),
        ("duplicate", wf(up + up), True),
        ("missing with", wf("      - uses: actions/"
                            "upload-artifact@v4\n"), True),
        ("wrong name", wf(up.replace("teamchat-binaries",
                                     "all")), True),
        ("extra path entry", wf(up + "            teamchat.db\n"),
         True),
        ("flow with", wf("      - uses: actions/upload-artifact@v4\n"
                         "        with: {name: teamchat-binaries}\n"),
         True),
        ("name first", wf("      - name: Upload\n"
                          "        uses: actions/upload-artifact@v4\n"
                          "        with:\n"
                          "          name: teamchat-binaries\n"
                          "          path: |\n"
                          "            teamchat\n"
                          "            teamserver\n"), True),
        ("step-level env", wf(up.replace(
            "        with:\n", "        env:\n          X: '1'\n"
            "        with:\n")), True),
        ("no jobs", {"ci.yml": "name: CI\n"}, True),
        ("floor", {}, True),
    ]
    for key, value in [("retention-days", "1"),
                       ("compression-level", "9"),
                       ("overwrite", "true"),
                       ("include-hidden-files", "true"),
                       ("if-no-files-found", "ignore")]:
        cases.append((key, extra(key, value), True))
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
    problems, uploads = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    for failure in failures:
        print("arch57-workflow-upload-input-boundary FAIL: %s"
              % failure)
    if failures:
        return 1
    print("arch57-workflow-upload-input-boundary-ok "
          "(%d workflows, %d uploads, exact inputs only)"
          % (len(files), uploads))
    return 0


if __name__ == "__main__":
    sys.exit(main())
