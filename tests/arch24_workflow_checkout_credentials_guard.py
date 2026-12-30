#!/usr/bin/env python3
"""arch-24: workflow checkout-credentials guard.

arch-22 pinned every uses: ref and arch-23 scoped the CI
token to contents: read, but actions/checkout persists
that token in .git/config by default, where later steps
(apt, sh run.sh on repo/PR code) run beside a stored
credential nothing consumes.

Contract over .github/workflows/*: every
actions/checkout step carries exactly one
persist-credentials: false under its own with: block
(missing, true, duplicate, or outside with: fails; the
key on a non-checkout step is dead config); workflow
and checkout floors stop vacuous passes. A future need
for the persisted credential names itself here in the
same commit. Under arch-18's cap; controls run first.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = MIN_CHECKOUTS = 1  # today's counts
STEP = re.compile(r"^([ ]*)-[ ]+(?:uses|name|run|id|if|env|"
                  r"with|shell|working-directory|"
                  r"continue-on-error|timeout-minutes):")
USES = re.compile(r"^(?:-[ ]+)?uses:[ ]*(\S+)")
WITH = re.compile(r"^with:[ ]*(.*)$")
PERSIST = re.compile(r"persist-credentials:[ ]*([^ \t,#}\]]+)")
FALSE = ("false", "False", "FALSE")


def indent_of(line):
    return len(line) - len(line.lstrip(" "))


def steps_of(text):
    """Step blocks (raw lines, dash first); a block ends at
    the next step dash or a line no deeper than the dash."""
    steps, current, step_indent = [], None, 0
    for line in text.splitlines():
        match = STEP.match(line)
        if match:
            current, step_indent = [line], len(match.group(1))
            steps.append(current)
        elif current is not None:
            if line.strip() and indent_of(line) <= step_indent:
                current = None
            else:
                current.append(line)
    return steps


def persist_values(lines):
    """persist-credentials values under with: only."""
    values, in_with, with_indent = [], False, 0
    for line in lines:
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        indent, key, key_indent = indent_of(line), stripped, indent_of(line)
        if key.startswith("- "):
            key, key_indent = key[2:].lstrip(" "), indent + 2
        if in_with and indent <= with_indent:
            in_with = False
        match = WITH.match(key)
        if match:
            inline = match.group(1).strip()
            if inline:
                values.extend(PERSIST.findall(inline))
            else:
                in_with, with_indent = True, key_indent
        elif (in_with and indent > with_indent
              and stripped.startswith("persist-credentials:")):
            values.extend(PERSIST.findall(stripped))
    return values


def check_step(path, lines):
    """(problems, is_checkout) for one step block."""
    problems, uses, total = [], [], 0
    for line in lines:
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        total += len(PERSIST.findall(stripped))
        match = USES.match(stripped)
        if match:
            uses.append(match.group(1).strip("'\""))
    checkout = any(u.split("@")[0].rstrip("/") == "actions/checkout"
                   or u.split("@")[0].startswith("actions/checkout/")
                   for u in uses)
    values = persist_values(lines)
    if checkout:
        if not values:
            problems.append("%s: actions/checkout without "
                            "persist-credentials: false under "
                            "with: -- token persists in "
                            ".git/config" % path)
        elif len(values) > 1:
            problems.append("%s: %d persist-credentials entries"
                            " -- exactly one false" % (path, len(values)))
        elif values[0].strip("'\"") not in FALSE:
            problems.append("%s: persist-credentials: %s -- only "
                            "false; a persisted credential needs "
                            "a named exception in this guard, "
                            "same commit" % (path, values[0]))
        if total != len(values):
            problems.append("%s: persist-credentials outside the "
                            "checkout with: block -- dead config"
                            % path)
    elif total:
        problems.append("%s: persist-credentials on a "
                        "non-checkout step -- dead config" % path)
    return problems, checkout


def check(files, min_workflows=0, min_checkouts=0):
    """files: {path: text}. Returns problem strings."""
    problems = []
    if len(files) < min_workflows:
        problems.append("only %d workflows found (floor %d);"
                        " glob or tree collapsed" % (len(files), min_workflows))
    checkouts = 0
    for path in sorted(files):
        for lines in steps_of(files[path]):
            found, is_checkout = check_step(path, lines)
            problems.extend(found)
            checkouts += 1 if is_checkout else 0
    if checkouts < min_checkouts:
        problems.append("only %d checkout steps found (floor %d);"
                        " parser collapsed" % (checkouts, min_checkouts))
    return problems


def synthetic_controls():
    """Each negative case must be caught."""
    head = "jobs:\n  c:\n    steps:\n"
    co = "      - uses: actions/checkout@v4\n"
    pc = "          persist-credentials: false\n"
    step = co + "        with:\n" + pc
    good = {"ci.yml": head + step + "      - run: sh run.sh\n"}
    cases = [
        ("positive", good, False),
        ("name-first, quoted false", {"ci.yml": head +
         "      - name: Checkout\n        uses: "
         "actions/checkout@v4\n        with:\n"
         "          persist-credentials: 'false'\n"}, False),
        ("flow with", {"ci.yml": head + co +
         "        with: {persist-credentials: false}\n"}, False),
        ("missing", {"ci.yml": head + co +
         "      - run: sh run.sh\n"}, True),
        ("true", {"ci.yml": head + step.replace("false", "true")}, True),
        ("duplicate", {"ci.yml": head + step + pc}, True),
        ("env not with", {"ci.yml": head + co + "        env:\n" + pc}, True),
        ("comment only", {"ci.yml": head + co +
         "        # persist-credentials: false\n"}, True),
        ("on run step", {"ci.yml": head + step +
         "      - run: sh run.sh\n        with:\n" + pc}, True),
        ("checkout floor", {"ci.yml": head +
         "      - run: sh run.sh\n"}, True),
        ("workflow floor", good, True),  # floor raised
    ]
    failures = []
    for name, files, expect in cases:
        problems = check(files,
                         99 if name == "workflow floor" else 0,
                         1 if name == "checkout floor" else 0)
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
                key = path.relative_to(ROOT).as_posix()
                files[key] = path.read_text(errors="ignore")
    failures.extend(check(files, MIN_WORKFLOWS, MIN_CHECKOUTS))
    if failures:
        for failure in failures:
            print("arch24-workflow-checkout-credentials FAIL: %s"
                  % failure)
        return 1
    print("arch24-workflow-checkout-credentials-ok (%d workflows,"
          " no persisted checkout token)" % len(files))
    return 0


if __name__ == "__main__":
    sys.exit(main())
