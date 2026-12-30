#!/usr/bin/env python3
"""arch-26: workflow script-injection guard.

arch-22..25 pinned uses: refs, scoped the token, stopped
checkout persisting it and banned privileged triggers /
secrets -- but nothing stops the classic injection edit:
interpolating an attacker-controlled context straight into
a run: script, e.g. run: echo "${{ github.event.issue.title }}"
or a branch/PR title in a block scalar. Actions substitutes
the expression textually before the shell ever parses it, so
quoting does not save it; a crafted title breaks out and
executes in CI with the read token and the checked-out tree.

Contract over .github/workflows/*: no ${{ }} expression
inside any run: value -- inline, quoted, plain-continuation
or block scalar (| / >), shell comments included, since
substitution precedes shell parsing. Values enter scripts
only through env: (substituted as data, then quoted by the
shell as "$VAR"), which this guard deliberately allows.
Workflow/run-step floors stop vacuous passes; a future need
names itself here in the same commit. Limit: env: values
still need shell quoting, which no line guard can judge;
that stays review's job. Synthetic controls run first,
under arch-18's cap.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS, MIN_RUNS = 1, 2  # today: ci.yml, apt + sh run.sh
RUN_KEY = re.compile(r"^([ ]*)(?:-[ ]+)?['\"]?run['\"]?[ ]*:[ ]*(.*)$")
EXPR = "${{"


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


def run_scripts(lines):
    """Yield (lineno, text, is_key) for each run: value plus
    its deeper-indented continuation / block-scalar lines.
    Block content is raw (shell comments still substitute);
    the key line itself is comment-stripped first."""
    idx = 0
    while idx < len(lines):
        match = RUN_KEY.match(strip_comment(lines[idx]))
        if not match:
            idx += 1
            continue
        # Column of the run key: dash steps offset it by "- ".
        stripped = lines[idx].lstrip(" ")
        key_indent = indent_of(lines[idx]) + (
            len(stripped) - len(stripped[1:].lstrip(" "))
            if stripped.startswith("-") else 0)
        yield idx + 1, match.group(2), True
        idx += 1
        while idx < len(lines):
            line = lines[idx]
            if line.strip() and indent_of(line) <= key_indent:
                break
            yield idx + 1, line, False
            idx += 1


def check(files, min_workflows=0, min_runs=0):
    """files: {path: text}. Returns (problems, run count)."""
    problems, total = [], 0
    if len(files) < min_workflows:
        problems.append("only %d workflows found (floor %d); glob or "
                        "tree collapsed" % (len(files), min_workflows))
    for path in sorted(files):
        for num, text, is_key in run_scripts(files[path].splitlines()):
            total += is_key
            if EXPR in text:
                problems.append(
                    "%s:%d: ${{ }} inside run: -- textual substitution "
                    "before shell parsing is script injection; pass "
                    "the value via env: and quote \"$VAR\" instead"
                    % (path, num))
    if total < min_runs:
        problems.append("only %d run: steps found (floor %d); parser "
                        "collapsed" % (total, min_runs))
    return problems, total


def synthetic_controls():
    """Each negative case must be caught."""
    def wf(body):
        return {"ci.yml": "name: CI\non: push\njobs:\n  c:\n"
                          "    steps:\n" + body}
    good = wf("      - env:\n"
              "          TITLE: ${{ github.event.issue.title }}\n"
              "        run: echo \"$TITLE\"\n"
              "      # run: echo ${{ github.event.x }} is banned\n"
              "      - run: sh run.sh\n")
    cases = [
        ("positive env pattern", good, False),
        ("inline expr", wf("      - run: echo ${{ github.sha }}\n"), True),
        ("quoted expr", wf('      - run: echo "${{ github.head_ref }}"\n'),
         True),
        ("block scalar", wf("      - run: |\n"
                            "          echo hi\n"
                            "          echo ${{ inputs.name }}\n"), True),
        ("folded scalar", wf("      - run: >-\n"
                             "          echo ${{ github.ref }}\n"), True),
        ("shell comment in block", wf("      - run: |\n"
                                      "          # ${{ github.event.x }}\n"
                                      "          echo hi\n"), True),
        ("plain continuation", wf("      - run: echo hello\n"
                                  "          ${{ github.event.x }}\n"), True),
        ("quoted key", wf("      - 'run': echo ${{ github.sha }}\n"), True),
        ("run floor", good, True),       # floor raised below
        ("workflow floor", {}, True),    # floor raised below
    ]
    failures = []
    for name, files, expect in cases:
        problems, _ = check(files, 1 if name == "workflow floor" else 0,
                            99 if name == "run floor" else 0)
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
    problems, total = check(files, MIN_WORKFLOWS, MIN_RUNS)
    failures.extend(problems)
    if failures:
        for failure in failures:
            print("arch26-workflow-script-injection FAIL: %s" % failure)
        return 1
    print("arch26-workflow-script-injection-ok (%d workflows, %d run "
          "steps, no expression inside run:)" % (len(files), total))
    return 0


if __name__ == "__main__":
    sys.exit(main())
