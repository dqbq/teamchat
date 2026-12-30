#!/usr/bin/env python3
"""arch-45: workflow delegation boundary guard.

arch-22..44 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets,
injection, runner, time, failure masking, if: skipping,
env-file state, artifacts, concurrency, trigger
coverage, check identity, shell/cwd, container,
deployment environment, job multiplication, the run
title, the job graph, the env: level and the cache
surface -- but every one of them reads only
.github/workflows/*.yml|yaml, and nothing pins
DELEGATION out of that scanned set. arch-22 explicitly
allows local ./ actions (versioned with the commit, so
they cannot drift), yet a composite
.github/actions/*/action.yml carries its own run:,
uses:, env: and if: steps that no arch-22..44 guard
ever scans, so judged steps hide outside every
boundary those guards drew. A reusable-workflow job
uses: owner/repo/.github/workflows/x.yml@v1 likewise
passes arch-22's version pin and arch-25 bans only
secrets: inherit, so the whole job -- runner, shell,
steps, artifact -- is delegated to a workflow no guard
here reads, while the check still reports as CI / c.

Contract over .github/workflows/*: every uses: value
is a direct action reference owner/repo[/path]@ref --
no local-path uses: (./, ../ or .github/ leading), no
reusable-workflow uses: (a .github/workflows/ segment
or a .yml/.yaml target), quoted and flow-map forms
count; and no .github/actions/**/action.yml|yaml
definition exists to be delegated to. A genuine
composite/reusable need names itself here, same
commit, with the arch guards extended to scan the
delegated steps. Comments stripped quote-aware;
workflow and step floors stop vacuous passes. Limit:
declared uses: only -- a uses:-shaped line inside a
run: block scalar fails closed, and docker:// stays
arch-22's digest call. Controls first, arch-18 cap.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
ACTION_PATTERNS = (".github/actions/**/action.yml",
                   ".github/actions/**/action.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
USES = re.compile(r"uses['\"]?[ ]*:[ ]*['\"]?([^\s,'\"}]+)")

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

def delegation(value):
    """Why a uses: value delegates judged steps outside
    the scanned workflows, or None for a direct action."""
    target = value.split("@", 1)[0]
    if target.startswith("."):
        return "local-path"
    if "/.github/workflows/" in "/" + target or \
            target.endswith((".yml", ".yaml")):
        return "reusable-workflow"
    return None

def check(files):
    """files: {path: text}. Returns (problems, hits)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the delegation "
                        "boundary is pinned over nothing")
    total = 0
    for path in sorted(files):
        if path.startswith(".github/actions/"):
            total += 1
            problems.append(
                "%s: composite action definition carries "
                "steps no arch-22..44 guard scans; name "
                "the need here, same commit" % path)
            continue
        lines = [strip_comment(l)
                 for l in files[path].splitlines()]
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        for num, line in enumerate(lines, 1):
            for value in USES.findall(line):
                kind = delegation(value)
                if kind:
                    total += 1
                    problems.append(
                        "%s:%d: uses: %s is %s delegation -- "
                        "judged steps leave the scanned "
                        "workflows; name the need here, "
                        "same commit" % (path, num, value, kind))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\njobs:\n  c:\n    runs-on: ubuntu-latest\n"
            "    steps:\n"
            "      - uses: actions/checkout@v4\n"
            "      - run: sh run.sh\n"
            "      - uses: actions/upload-artifact@v4\n")
    def wf(body):
        return {".github/workflows/ci.yml": body}
    def step(extra):
        return wf(good + extra)
    cases = [
        ("exact", wf(good), False),
        ("comment", wf("# no ./.github/actions or reusable\n"
                       + good), False),
        ("echo ok", wf(good.replace(
            "sh run.sh", "echo ./.github/actions/x")), False),
        ("subpath action", step(
            "      - uses: actions/cache/restore@v4\n"), False),
        ("docker digest", step(
            "      - uses: docker://alpine@sha256:"
            + "a" * 64 + "\n"), False),
        ("local action", step(
            "      - uses: ./.github/actions/local\n"), True),
        ("local quoted", step(
            "      - uses: './.github/actions/local'\n"), True),
        ("parent action", step(
            "      - uses: ../actions/local\n"), True),
        ("bare github path", step(
            "      - uses: .github/actions/local\n"), True),
        ("flow local", step(
            "      - {uses: ./.github/actions/local}\n"), True),
        ("reusable remote", wf(good +
            "  d:\n"
            "    uses: owner/repo/.github/workflows/"
            "ci.yml@v1\n"), True),
        ("reusable local", wf(
            "name: CI\njobs:\n  c:\n"
            "    uses: ./.github/workflows/ci.yml\n"), True),
        ("reusable yaml", step(
            "      - uses: owner/repo/ci.yaml@v1\n"), True),
        ("action definition",
         dict(wf(good),
              **{".github/actions/local/action.yml":
                 "runs:\n  using: composite\n"}), True),
        ("no steps", wf("name: CI\njobs:\n  c:\n"), True),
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
             for pat in PATTERNS + ACTION_PATTERNS
             for p in sorted(ROOT.glob(pat)) if p.is_file()}
    problems, found = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch45-workflow-delegation-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch45-workflow-delegation-boundary-ok "
          "(%d workflow, %d delegation surface, none allowed)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
