#!/usr/bin/env python3
"""arch-32: workflow artifact boundary guard.

arch-22..31 pinned uses: refs, token scope, checkout
credentials, triggers/secrets, injection, WHERE CI
runs, HOW LONG, failure masking, if: skipping and
cross-step env-file state -- but nothing bounds what
leaves CI as an artifact, or re-enters as one. ci.yml
uploads teamchat/teamserver; path: . or '*' would ship
the whole tree (.git, databases, stray credentials),
include-hidden-files: true adds dotfiles, and
if-no-files-found: ignore lets a missing binary pass
as a release. Conversely download-artifact pulls a
stored blob from another run into the judge, where a
poisoned/stale artifact stands in for judged code:
a stored-blob boundary, distinct from arch-31.

Contract over .github/workflows/*: at least one upload-artifact
step, every one a plain uses: step whose with: names exactly
teamchat-binaries and a path: listing exactly teamchat and
teamserver once each (no wildcard/tree/dotfile/extra fits),
no hidden files, no silent missing file; download-artifact
nowhere. Comments stripped; jobs/steps floors stop vacuous
passes. Limit: declared, not measured -- binary contents stay
CI/review's job; a rename names itself here, same commit.
Controls first, under the arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
NAME = "teamchat-binaries"
PATHS = {"teamchat", "teamserver"}
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
USES = re.compile(r"^([ ]*)-[ ]+uses['\"]?[ ]*:[ ]*['\"]?([^'\"\s]+)")
KEY = re.compile(r"^([ ]*)([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")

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
    return value.strip().strip("'\"")

def indent_of(line):
    return len(line) - len(line.lstrip(" "))

def check_upload(path, num, block):
    """block: lines deeper than the uses: step."""
    at = next((i for i, l in enumerate(block)
               if (m := KEY.match(l)) and m.group(2) == "with"), None)
    if at is None:
        return ["%s:%d: upload-artifact without with:" % (path, num)]
    with_indent = indent_of(block[at])
    vals = {"name": [], "include-hidden-files": [],
            "if-no-files-found": []}
    paths = []
    for idx in range(at + 1, len(block)):
        match = KEY.match(block[idx])
        if not match or len(match.group(1)) <= with_indent:
            continue
        key, value = match.group(2), unquote(match.group(3))
        if key in vals:
            vals[key].append(value if key == "name" else value.lower())
        elif key == "path":
            if value in ("", "|", ">", "|-", ">-", "|+", ">+"):
                entries = []
                for sub in block[idx + 1:]:
                    if sub.strip() and \
                            indent_of(sub) <= len(match.group(1)):
                        break
                    if sub.strip():
                        entries.append(unquote(sub))
                paths.append(entries)
            else:
                paths.append([value])
    problems = []
    if vals["name"] != [NAME]:
        problems.append("%s:%d: name must be %r, got %r"
                        % (path, num, NAME, vals["name"]))
    if len(paths) != 1 or sorted(paths[0]) != sorted(PATHS):
        problems.append("%s:%d: path must list exactly %s once "
                        "each, got %r" % (path, num, sorted(PATHS), paths))
    if "true" in vals["include-hidden-files"]:
        problems.append("%s:%d: hidden files ship" % (path, num))
    if any(v != "error" for v in vals["if-no-files-found"]):
        problems.append("%s:%d: if-no-files-found must be error"
                        % (path, num))
    return problems

def check(files, min_workflows=0):
    """files: {path: text}. Returns (problems, upload count)."""
    problems, uploads = [], 0
    if len(files) < min_workflows:
        problems.append("%d workflows, floor %d" % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        if not any(JOBS.match(l) for l in lines):
            problems.append("%s: no jobs: mapping" % path)
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        for num, line in enumerate(lines, 1):
            if "download-artifact" in line:
                problems.append("%s:%d: download ingress" % (path, num))
            if "upload-artifact" not in line:
                continue
            match = USES.match(line)
            if not match or "upload-artifact" not in match.group(2):
                problems.append("%s:%d: upload not plain uses:" % (path, num))
                continue
            uploads += 1
            block = []
            for sub in lines[num:]:
                if sub.strip() and indent_of(sub) <= len(match.group(1)):
                    break
                block.append(sub)
            problems.extend(check_upload(path, num, block))
    if not uploads:
        problems.append("no upload-artifact step")
    return problems, uploads

def synthetic_controls():
    """Each negative case must be caught."""
    up = ("      - uses: actions/upload-artifact@v4\n"
          "        with:\n          name: teamchat-binaries\n"
          "          path: |\n            teamchat\n"
          "            teamserver\n")
    def wf(body):
        return {"ci.yml": "jobs:\n  c:\n    steps:\n"
                "      - run: sh run.sh\n" + body}
    def add(key):
        return wf(up.replace("path: |", key + "\n          path: |"))
    cases = [
        ("exact", wf(up), False), ("no upload", wf(""), True),
        ("comment", wf("      # no download-artifact\n" + up), False),
        ("missing=error", add("if-no-files-found: error"), False),
        ("download", wf(up + "      - uses: actions/"
                        "download-artifact@v4\n"), True),
        ("wildcard", wf(up.replace("teamserver", "*")), True),
        ("tree", wf(up.replace("teamserver", ".")), True),
        ("extra", wf(up + "            teamchat.db\n"), True),
        ("missing bin", wf(up.replace("            teamserver\n", "")), True),
        ("duplicate", wf(up.replace("teamserver", "teamchat")), True),
        ("wrong name", wf(up.replace("teamchat-binaries", "all")), True),
        ("hidden", add("include-hidden-files: true"), True),
        ("silent", add("if-no-files-found: ignore"), True),
        ("inline", wf(up.replace("path: |\n            teamchat\n"
                                 "            teamserver\n",
                                 "path: teamchat\n")), True),
        ("flow", wf("      - {uses: actions/upload-artifact@v4}\n"), True),
        ("no jobs", {"ci.yml": "name: CI\n"}, True), ("floor", {}, True),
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
    problems, uploads = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    for failure in failures:
        print("arch32-workflow-artifact-boundary FAIL: %s" % failure)
    if failures:
        return 1
    print("arch32-workflow-artifact-boundary-ok (%d workflows, "
          "%d uploads, binaries only)" % (len(files), uploads))
    return 0


if __name__ == "__main__":
    sys.exit(main())
