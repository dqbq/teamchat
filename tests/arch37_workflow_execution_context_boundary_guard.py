#!/usr/bin/env python3
"""arch-37: workflow execution-context boundary guard.

arch-22..36 pinned uses: refs, token scope, checkout
credentials/source, privileged triggers/secrets, injection,
runner, time, failure masking, if: skipping, env-file
state, artifacts, concurrency, trigger coverage and check
identity -- but nothing pins the context a run: step
executes in. ci.yml relies on GitHub's defaults everywhere:
the default shell (bash -e {0} on ubuntu-latest) and the
workspace-root working directory, which is what
`sh run.sh`, the apt step and the artifact paths assume.
Add a defaults: block, a step shell: or a
working-directory: at any level and every script is
silently reinterpreted or relocated while arch-22..36 stay
green: shell: python/pwsh or a custom template re-reads
the script in another language, even shell: bash swaps
the default invocation for bash --noprofile --norc
-eo pipefail (failure semantics arch-29 never sees), and
working-directory: runs the steps in a tree other than
the one arch-33 pinned checkout to -- or an empty one,
where a relative script path tests nothing.

Contract over .github/workflows/*: no defaults:, shell:
or working-directory: key at any level -- workflow, job,
step, step-start (`- shell:`), quoted-key and flow-map
(`- {run: ..., shell: ...}`) forms all count; a genuine
need for an override names itself here, same commit.
env: stays the sanctioned way to pass values into a step
(arch-26/31). Comments stripped quote-aware; workflow and
step floors stop vacuous passes. Limit: declared keys
only -- a key-shaped line inside a run: block scalar
fails closed, and YAML anchors cannot hide a key whose
definition line is itself checked. Controls first."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATTERNS = (".github/workflows/*.yml", ".github/workflows/*.yaml")
STEP = re.compile(r"^[ ]*-[ ]+(?:uses|run)['\"]?[ ]*:")
KEYS = r"(defaults|shell|working-directory)"
LINE_KEY = re.compile(
    r"^[ ]*(?:-[ ]+)?['\"]?" + KEYS + r"['\"]?[ ]*:")
FLOW_KEY = re.compile(r"[{,][ ]*['\"]?" + KEYS + r"['\"]?[ ]*:")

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

def keys_on(line):
    """Execution-context keys declared on one stripped line."""
    match = LINE_KEY.match(line)
    if match:
        return [match.group(1)]
    stripped = line.strip()
    if stripped.startswith(("- {", "{")):
        return FLOW_KEY.findall(line)
    return []

def check(files):
    """files: {path: text}. Returns (problems, key count)."""
    problems = []
    if not files:
        problems.append("no workflow files -- the execution "
                        "context is pinned over nothing")
    total = 0
    for path in sorted(files):
        lines = [strip_comment(l)
                 for l in files[path].splitlines()]
        if not any(STEP.match(l) for l in lines):
            problems.append("%s: no uses:/run: step" % path)
        for num, line in enumerate(lines, 1):
            for key in keys_on(line):
                total += 1
                problems.append(
                    "%s:%d: %s: overrides the default shell / "
                    "workspace-root cwd every run: assumes; "
                    "name the need here, same commit"
                    % (path, num, key))
    return problems, total

def synthetic_controls():
    """Each negative case must be caught."""
    good = ("name: CI\njobs:\n  c:\n    steps:\n"
            "      - run: sh run.sh\n")
    def wf(body):
        return {".github/workflows/ci.yml": body}
    cases = [
        ("exact", wf(good), False),
        ("comment", wf("# shell: python\n" + good), False),
        ("env ok", wf(good + "        env:\n"
                      "          X: '1'\n"), False),
        ("echo ok", wf(good.replace(
            "sh run.sh", "echo shell: bash")), False),
        ("defaults top", wf("defaults:\n  run:\n"
                            "    shell: bash\n" + good), True),
        ("defaults job", wf(good.replace(
            "  c:\n", "  c:\n    defaults:\n      run:\n"
            "        working-directory: sub\n")), True),
        ("step shell", wf(good + "        shell: python\n"),
         True),
        ("step-start shell", wf(good +
            "      - shell: pwsh\n        run: true\n"), True),
        ("shell bash", wf(good + "        shell: bash\n"),
         True),
        ("quoted shell", wf(good + "        'shell': bash\n"),
         True),
        ("flow shell", wf(good +
            "      - {run: true, shell: python}\n"), True),
        ("working-directory", wf(
            good + "        working-directory: .\n"), True),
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
             for pat in PATTERNS for p in sorted(ROOT.glob(pat))
             if p.is_file()}
    problems, found = check(files)
    failures.extend(problems)
    for failure in failures:
        print("arch37-workflow-execution-context-boundary "
              "FAIL: %s" % failure)
    if failures:
        return 1
    print("arch37-workflow-execution-context-boundary-ok "
          "(%d workflow, %d context keys, default shell/cwd)"
          % (len(files), found))
    return 0

if __name__ == "__main__":
    sys.exit(main())
