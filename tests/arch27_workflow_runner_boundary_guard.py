#!/usr/bin/env python3
"""arch-27: workflow runner-boundary guard.

arch-22..26 pinned uses: refs, scoped the token, stopped
checkout persisting it, banned privileged triggers /
secrets and script injection -- but nothing pins WHERE CI
runs. runs-on: self-hosted (or a custom label, a runner
group, or ${{ matrix.os }} hiding either) would execute
checked-out push/PR code via sh run.sh on a persistent
machine outside GitHub's disposable sandbox: the owner's
own host, with its filesystem, network and credentials,
surviving between runs. That reopens every boundary the
earlier guards closed, one level down.

Contract over .github/workflows/*: every runs-on: value
-- scalar, quoted, flow sequence or block sequence --
names only GitHub-hosted labels (ubuntu-*/windows-*/
macos-*); the self-hosted token appears nowhere outside
comments, so a matrix cannot smuggle it in; expressions
and the group:/labels: mapping form fail, since both hide
the real target from a line guard. Workflow/runs-on
floors stop vacuous passes; a future self-hosted need
names itself here in the same commit, with its isolation
story. Limit: a GitHub-hosted label is trusted as named;
runner-image contents stay GitHub's side of the boundary.
Synthetic controls run first, under arch-18's cap.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS, MIN_RUNNERS = 1, 1  # today: ci.yml, ubuntu-latest
RUNS_ON = re.compile(r"^([ ]*)(?:-[ ]+)?['\"]?runs-on['\"]?[ ]*:[ ]*(.*)$")
LABEL = re.compile(r"^(?:ubuntu|windows|macos)-[a-z0-9]+"
                   r"(?:[.-][a-z0-9]+)*$")
SELF_HOSTED = re.compile(r"\bself-hosted\b", re.IGNORECASE)


def indent_of(line):
    return len(line) - len(line.lstrip(" "))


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


def labels_of(value):
    """Labels from a scalar or flow-sequence runs-on value."""
    value = value.strip()
    if value[:1] == "[" and value[-1:] == "]":
        return [v.strip().strip("'\"") for v in value[1:-1].split(",")
                if v.strip()]
    return [value.strip("'\"")] if value else []


def check(files, min_workflows=0, min_runners=0):
    """files: {path: text}. Returns (problems, runs-on count)."""
    problems, total = [], 0
    if len(files) < min_workflows:
        problems.append("only %d workflows found (floor %d); glob or "
                        "tree collapsed" % (len(files), min_workflows))
    for path in sorted(files):
        lines = [strip_comment(l) for l in files[path].splitlines()]
        for num, line in enumerate(lines, 1):
            if SELF_HOSTED.search(line):
                problems.append(
                    "%s:%d: self-hosted runner -- checked-out code "
                    "would run on a persistent host outside GitHub's "
                    "disposable sandbox; name any exception in this "
                    "guard, same commit" % (path, num))
        idx = 0
        while idx < len(lines):
            match = RUNS_ON.match(lines[idx])
            if not match:
                idx += 1
                continue
            total += 1
            num, labels = idx + 1, labels_of(match.group(2))
            key_indent = indent_of(lines[idx])
            idx += 1
            while idx < len(lines):
                line = lines[idx]
                if line.strip() and indent_of(line) <= key_indent:
                    break
                item = line.strip()
                if item.startswith("- "):
                    labels.extend(labels_of(item[2:]))
                elif item:
                    problems.append(
                        "%s:%d: runs-on mapping/continuation form "
                        "(%r) hides the runner target; name plain "
                        "GitHub-hosted labels" % (path, idx + 1, item))
                idx += 1
            if not labels:
                problems.append("%s:%d: runs-on names no label"
                                % (path, num))
            for label in labels:
                if "${{" in label:
                    problems.append(
                        "%s:%d: runs-on expression %r hides the "
                        "runner target; name the label literally"
                        % (path, num, label))
                elif not LABEL.match(label):
                    problems.append(
                        "%s:%d: runs-on label %r is not a GitHub-"
                        "hosted ubuntu-*/windows-*/macos-* label"
                        % (path, num, label))
    if total < min_runners:
        problems.append("only %d runs-on found (floor %d); parser "
                        "collapsed" % (total, min_runners))
    return problems, total


def synthetic_controls():
    """Each negative case must be caught."""
    def wf(body):
        return {"ci.yml": "name: CI\non: push\njobs:\n  c:\n" + body}
    good = wf("    # never self-hosted here\n"
              "    runs-on: ubuntu-latest\n")
    cases = [
        ("positive", good, False),
        ("flow sequence", wf("    runs-on: [ubuntu-24.04]\n"), False),
        ("block sequence", wf("    runs-on:\n      - macos-14\n"), False),
        ("quoted label", wf("    runs-on: 'windows-2022'\n"), False),
        ("self-hosted", wf("    runs-on: self-hosted\n"), True),
        ("self-hosted list", wf("    runs-on: [self-hosted, linux]\n"),
         True),
        ("self-hosted block", wf("    runs-on:\n      - self-hosted\n"),
         True),
        ("custom label", wf("    runs-on: my-own-runner\n"), True),
        ("expression", wf("    runs-on: ${{ matrix.os }}\n"), True),
        ("matrix smuggle", wf("    strategy:\n      matrix:\n"
                              "        os: [self-hosted]\n"
                              "    runs-on: ubuntu-latest\n"), True),
        ("group mapping", wf("    runs-on:\n      group: big\n"
                             "      labels: [ubuntu-latest]\n"), True),
        ("empty runs-on", wf("    runs-on:\n"), True),
        ("runner floor", good, True),    # floor raised below
        ("workflow floor", {}, True),    # floor raised below
    ]
    failures = []
    for name, files, expect in cases:
        problems, _ = check(files, 1 if name == "workflow floor" else 0,
                            99 if name == "runner floor" else 0)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append("synthetic %r wrongly flagged: %s"
                            % (name, problems))
    return failures


def main():
    failures = synthetic_controls()
    files = {}
    for pattern in PATTERNS:
        for path in sorted(ROOT.glob(pattern)):
            if path.is_file():
                files[path.relative_to(ROOT).as_posix()] = \
                    path.read_text(errors="ignore")
    problems, total = check(files, MIN_WORKFLOWS, MIN_RUNNERS)
    failures.extend(problems)
    if failures:
        for failure in failures:
            print("arch27-workflow-runner-boundary FAIL: %s" % failure)
        return 1
    print("arch27-workflow-runner-boundary-ok (%d workflows, %d "
          "runs-on, GitHub-hosted labels only)" % (len(files), total))
    return 0


if __name__ == "__main__":
    sys.exit(main())
