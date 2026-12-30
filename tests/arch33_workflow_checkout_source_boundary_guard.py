#!/usr/bin/env python3
"""arch-33: workflow checkout-source boundary guard.

arch-22..32 pinned uses: refs, token scope, checkout
credentials, triggers/secrets, injection, WHERE CI
runs, HOW LONG, failure masking, if: skipping,
cross-step env state and artifact ingress/egress --
but nothing pins WHAT checkout fetches. arch-24 stops
the token persisting in .git/config, yet a with: ref:
would judge a different branch/commit than the one
that triggered the run, repository: a different repo,
path: a tree outside the workspace, submodules:
recursive unreviewed nested code, and token:/ssh-key:/
github-server-url: a different credential or source
host; fetch-depth:/lfs:/clean: reshape the tree. A
green run then proves some other tree, not the pushed
commit: a source boundary, distinct from arch-24's
credential persistence and arch-32's stored blobs.

Contract over .github/workflows/*: exactly one
checkout per workflow, a plain uses: step whose block
is exactly with: {persist-credentials: false} and no
other key at any level, so checkout defaults fetch
the triggering repo and commit into the workspace,
without submodules. Comments stripped; jobs/steps
floors stop vacuous passes. Limit: declared, not
measured -- the checkout action's internals and the
runner workspace stay CI/review's job; a genuine
override need names itself here, same commit.
Controls first, under the arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
MIN_WORKFLOWS = 1  # ci.yml
JOBS = re.compile(r"^['\"]?jobs['\"]?[ ]*:")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
USES = re.compile(r"^([ ]*)-[ ]+uses['\"]?[ ]*:[ ]*['\"]?([^'\"\s]+)")
KEY = re.compile(r"^([ ]*)([A-Za-z0-9_-]+)['\"]?[ ]*:[ ]*(.*)$")
EXACT = [("with", ""), ("persist-credentials", "false")]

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

def check_checkout(path, num, block):
    """block: lines deeper than the uses: step. Its keys, in
    order, must be exactly EXACT -- any extra key is a source
    override (ref/repository/path/submodules/token/...) or
    dead config, and any missing key breaks the default."""
    keys = []
    for line in block:
        if not line.strip():
            continue
        match = KEY.match(line)
        if not match:
            return ["%s:%d: unparsed line in checkout block: %r"
                    % (path, num, line.strip())]
        keys.append((match.group(2),
                     match.group(3).strip().strip("'\"").lower()))
    if keys != EXACT:
        return ["%s:%d: checkout block must be exactly with: "
                "{persist-credentials: false}, got %r -- no "
                "ref/repository/path/submodules/token/ssh-key/"
                "github-server-url override; judge the "
                "triggering commit" % (path, num, keys)]
    return []

def check(files, min_workflows=0):
    """files: {path: text}. Returns (problems, checkout count)."""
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
        checkouts = 0
        for num, line in enumerate(lines, 1):
            if "actions/checkout" not in line:
                continue
            match = USES.match(line)
            if not match or "actions/checkout" not in match.group(2):
                problems.append("%s:%d: checkout not plain uses:"
                                % (path, num))
                continue
            checkouts += 1
            block = []
            for sub in lines[num:]:
                if sub.strip() and indent_of(sub) <= len(match.group(1)):
                    break
                block.append(sub)
            problems.extend(check_checkout(path, num, block))
        total += checkouts
        if checkouts != 1:
            problems.append("%s: exactly one checkout per "
                            "workflow, got %d" % (path, checkouts))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    co = ("      - uses: actions/checkout@v4\n"
          "        with:\n"
          "          persist-credentials: false\n")
    def wf(body):
        return {"ci.yml": "jobs:\n  c:\n    steps:\n" + body +
                "      - run: sh run.sh\n"}
    def extra(key, value):
        return wf(co + "          %s: %s\n" % (key, value))
    cases = [
        ("exact", wf(co), False),
        ("comment", wf("      # never add ref: or repository:\n"
                       + co), False),
        ("quoted false", wf(co.replace("false", "'false'")), False),
        ("no checkout", wf(""), True),
        ("duplicate", wf(co + co), True),
        ("missing with", wf("      - uses: actions/checkout@v4\n"),
         True),
        ("persist true", wf(co.replace("false", "true")), True),
        ("flow with", wf("      - uses: actions/checkout@v4\n"
                         "        with: {persist-credentials: "
                         "false}\n"), True),
        ("name first", wf("      - name: Checkout\n"
                          "        uses: actions/checkout@v4\n"
                          "        with:\n"
                          "          persist-credentials: false\n"),
         True),
        ("step-level ref", wf(co.replace(
            "        with:\n", "        ref: main\n        with:\n")),
         True),
        ("no jobs", {"ci.yml": "name: CI\n"}, True),
        ("floor", {}, True),
    ]
    for key, value in [("ref", "main"), ("repository", "evil/x"),
                       ("path", "../elsewhere"),
                       ("submodules", "recursive"),
                       ("fetch-depth", "0"), ("fetch-tags", "true"),
                       ("sparse-checkout", "src"),
                       ("token", "secret"), ("ssh-key", "secret"),
                       ("github-server-url", "https://evil.example"),
                       ("lfs", "true"), ("clean", "false")]:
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
    problems, checkouts = check(files, MIN_WORKFLOWS)
    failures.extend(problems)
    for failure in failures:
        print("arch33-workflow-checkout-source-boundary FAIL: %s"
              % failure)
    if failures:
        return 1
    print("arch33-workflow-checkout-source-boundary-ok "
          "(%d workflows, %d checkouts, triggering commit only)"
          % (len(files), checkouts))
    return 0


if __name__ == "__main__":
    sys.exit(main())
