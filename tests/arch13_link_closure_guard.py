#!/usr/bin/env python3
"""arch-13: link-closure guard for the shipped binaries.

arch-06 pins that every tests/* file and src/**/*.c module is
named somewhere in run.sh, and arch-12 pins include direction,
but neither pins that a shipped binary links exactly the modules
its entry reaches. Two drifts pass every existing guard green:

* a module stays on the teamchat/teamserver compile line after
  its #include (and call site) was dropped -- e.g. by a
  stale-base clobber -- so dead code ships in the binary and
  the feature it carried is silently gone; and
* an entry or module gains a #include whose paired .c never
  joins the compile line, which still links green while the
  declared symbols go unused, so the wiring looks done and is
  not.

The contract, machine-checked over the two shipped compile
lines in run.sh (`-o teamchat`, `-o teamserver`):

* exactly one compile line per shipped binary, no source
  listed twice on it, and the entry file itself linked;
* the linked .c set equals the include-closure from the entry:
  entry includes resolve to their paired .c, transitively
  through each reached module's own quoted includes;
* "teamchat.h" resolves to the facade src/core/teamchat.c;
* a header with no paired .c is allowed only when named in
  HEADER_ONLY (today src/security/escape_js.h), and that
  allowlist is stale-proof: a vanished header, or one that
  gains a paired .c, fails until the list is updated.

A new module joins a binary by include + link line in the same
push. Comments are stripped before scanning includes, and
comment lines in run.sh cannot fake a compile line. Synthetic
negative controls run first, and floors on each binary's
source count keep a collapsed parse from passing silently.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# binary -> (entry file, floor on linked sources). Floors sit
# below today's counts (teamchat 15, teamserver 29) so ordinary
# growth passes, but a collapsed parse cannot pass silently.
BINARIES = {
    "teamchat": ("teamchat.c", 10),
    "teamserver": ("teamserver.c", 20),
}
FACADE = "src/core/teamchat.c"
HEADER_ONLY = {"src/security/escape_js.h"}

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.M)
BARE = re.compile(r"^[a-z0-9_]+\.h$")


def strip_c_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def quoted_includes(text):
    return INCLUDE.findall(strip_c_comments(text))


def parse_link_lines(run_text):
    """{binary: [[linked .c, ...], ...]} from run.sh.

    Only non-comment lines with `-o <binary>` for a shipped
    binary count; unit-test lines (`-o /tmp/...`) are ignored.
    Backslash continuations are joined first so a wrapped
    compile line still parses as one line.
    """
    found = {name: [] for name in BINARIES}
    joined = run_text.replace("\\\n", " ")
    for line in joined.splitlines():
        if line.lstrip().startswith("#"):
            continue
        tokens = line.split()
        if "-o" not in tokens:
            continue
        idx = tokens.index("-o")
        if idx + 1 >= len(tokens):
            continue
        output = tokens[idx + 1]
        if output in found:
            found[output].append(
                [t for t in tokens if t.endswith(".c")])
    return found


def resolve(includer, target, existing, header_only):
    """Resolve one quoted include to its paired .c.

    Returns (paired_c_or_None, error_or_None). None with no
    error means an allowlisted header-only header.
    """
    if target == "teamchat.h":
        header, paired = "include/teamchat.h", FACADE
    elif target.startswith("src/") and target.endswith(".h"):
        header, paired = target, target[:-2] + ".c"
    elif target.startswith("../") and target.endswith(".h"):
        parts = includer.split("/")
        if len(parts) != 3 or parts[0] != "src":
            return None, ("cross-layer spelling from a non-module "
                          "includer; the closure cannot place it")
        header = "src/" + target[3:]
        paired = header[:-2] + ".c"
    elif BARE.match(target):
        parts = includer.split("/")
        if len(parts) != 3 or parts[0] != "src":
            return None, ("bare internal header from a non-module "
                          "includer; name it src/<layer>/<name>.h")
        header = "/".join(parts[:2]) + "/" + target
        paired = header[:-2] + ".c"
    else:
        return None, "unrecognised include spelling"
    if header not in existing:
        return None, "%s does not exist" % header
    if paired in existing:
        return paired, None
    if header in header_only:
        return None, None
    return None, ("%s has no paired %s and is not in "
                  "HEADER_ONLY" % (header, paired))


def check(sources_by_binary, texts, existing,
          header_only=HEADER_ONLY, min_sizes=None):
    """sources_by_binary: parse_link_lines output shape.
    texts: {relative .c path: source text}. existing: set of
    relative paths in the tree. Returns (fails, stats)."""
    fails = []
    stats = {}
    for header in sorted(header_only):
        if header not in existing:
            fails.append("HEADER_ONLY names %s, which is gone; "
                         "drop the stale entry" % header)
        elif header[:-2] + ".c" in existing:
            fails.append("HEADER_ONLY names %s, but %s now "
                         "exists; link the paired module and "
                         "drop the entry"
                         % (header, header[:-2] + ".c"))
    for binary in sorted(BINARIES):
        entry, floor = BINARIES[binary]
        if min_sizes is not None:
            floor = min_sizes.get(binary, 0)
        lines = sources_by_binary.get(binary, [])
        if len(lines) != 1:
            fails.append("%s: expected exactly one `-o %s` "
                         "compile line in run.sh, found %d"
                         % (binary, binary, len(lines)))
            continue
        linked = lines[0]
        for dup in sorted({s for s in linked
                           if linked.count(s) > 1}):
            fails.append("%s: %s listed twice on the compile "
                         "line" % (binary, dup))
        if entry not in linked:
            fails.append("%s: entry %s is not on its own "
                         "compile line" % (binary, entry))
        if len(set(linked)) < floor:
            fails.append("%s: only %d linked sources (floor "
                         "%d); parse collapsed?"
                         % (binary, len(set(linked)), floor))
        required = {entry}
        queue = [entry]
        while queue:
            current = queue.pop()
            if current not in texts:
                fails.append("%s: %s is required but has no "
                             "readable source in the tree"
                             % (binary, current))
                continue
            for target in quoted_includes(texts[current]):
                paired, error = resolve(current, target,
                                        existing, header_only)
                if error:
                    fails.append("%s: %s includes %r: %s"
                                 % (binary, current, target,
                                    error))
                elif paired and paired not in required:
                    required.add(paired)
                    queue.append(paired)
        stats[binary] = len(required)
        for missing in sorted(required - set(linked)):
            fails.append("%s: %s is in the include-closure "
                         "from %s but not linked; add it to "
                         "the compile line in the same push "
                         "as the include"
                         % (binary, missing, entry))
        for extra in sorted(set(linked) - required):
            fails.append("%s: %s is linked but unreachable "
                         "from %s by includes; dead module "
                         "shipping, or its include/call was "
                         "dropped" % (binary, extra, entry))
    return fails, stats


def negative_controls():
    """Each check must catch its synthetic violation, and the
    legitimate shape of today's tree must pass."""
    existing = {
        "include/teamchat.h",
        "src/api/form.c", "src/api/form.h",
        "src/api/room_param.c", "src/api/room_param.h",
        "src/core/core.c", "src/core/core.h",
        "src/core/teamchat.c",
        "src/db/db.c", "src/db/db.h",
        "src/security/escape_js.h",
        "src/security/reply_integrity.c",
        "src/security/reply_integrity.h",
    }
    texts = {
        "teamchat.c": '#include "src/core/core.h"\n'
                      '#include "teamchat.h"\n',
        "teamserver.c": '#include "src/api/room_param.h"\n'
                        '#include "src/security/escape_js.h"\n',
        "src/core/teamchat.c": '#include "teamchat.h"\n'
                               '#include "core.h"\n'
                               '#include "../db/db.h"\n',
        "src/core/core.c": '#include "core.h"\n'
                           '#include "../security/'
                           'reply_integrity.h"\n',
        "src/db/db.c": '#include "db.h"\n',
        "src/security/reply_integrity.c":
            '#include "reply_integrity.h"\n',
        "src/api/room_param.c": '#include "room_param.h"\n'
                                '#include "form.h"\n',
        "src/api/form.c": '#include "form.h"\n',
    }
    good = {
        "teamchat": [["teamchat.c", "src/core/teamchat.c",
                      "src/core/core.c", "src/db/db.c",
                      "src/security/reply_integrity.c"]],
        # form.c arrives transitively via room_param.c.
        "teamserver": [["teamserver.c",
                        "src/api/room_param.c",
                        "src/api/form.c"]],
    }
    no_floor = {"teamchat": 0, "teamserver": 0}
    bad = []
    fails, _ = check(good, texts, existing, min_sizes=no_floor)
    if fails:
        bad.append("good tree rejected: %s" % fails)

    def caught(label, sources=None, texts_=None, existing_=None,
               header_only=HEADER_ONLY, min_sizes=no_floor):
        fails, _ = check(sources if sources is not None else good,
                         texts_ if texts_ is not None else texts,
                         existing_ if existing_ is not None
                         else existing,
                         header_only=header_only,
                         min_sizes=min_sizes)
        if not fails:
            bad.append("%s not caught" % label)

    def variant(binary, linked):
        sources = {k: [list(line) for line in v]
                   for k, v in good.items()}
        sources[binary] = [linked]
        return sources

    # Included (transitively) but dropped from the link line.
    caught("transitive module unlinked",
           variant("teamchat",
                   [s for s in good["teamchat"][0]
                    if s != "src/db/db.c"]))
    caught("direct module unlinked",
           variant("teamserver",
                   [s for s in good["teamserver"][0]
                    if s != "src/api/room_param.c"]))
    # Linked but unreachable: the dropped-include clobber shape.
    caught("dead module linked",
           variant("teamchat",
                   good["teamchat"][0] + ["src/api/form.c"]))
    caught("duplicate source",
           variant("teamchat",
                   good["teamchat"][0] + ["src/db/db.c"]))
    caught("entry missing from its line",
           variant("teamchat", good["teamchat"][0][1:]))
    # Missing / duplicated compile line.
    sources = variant("teamserver", good["teamserver"][0])
    sources["teamserver"] = []
    caught("compile line missing", sources)
    sources = variant("teamserver", good["teamserver"][0])
    sources["teamserver"] = sources["teamserver"] * 2
    caught("compile line duplicated", sources)
    # Header with no paired .c and no allowlist entry.
    texts2 = dict(texts)
    texts2["teamserver.c"] = (texts["teamserver.c"] +
                              '#include "src/api/orphan.h"\n')
    caught("unpaired header included", texts_=texts2,
           existing_=existing | {"src/api/orphan.h"})
    # Included header that does not exist at all.
    texts3 = dict(texts)
    texts3["teamserver.c"] = (texts["teamserver.c"] +
                              '#include "src/api/ghost.h"\n')
    caught("missing header included", texts_=texts3)
    # Stale HEADER_ONLY entries, both directions.
    caught("header-only entry vanished",
           header_only=HEADER_ONLY | {"src/security/gone.h"})
    caught("header-only gained a paired .c",
           existing_=existing | {"src/security/escape_js.c"})
    # Floors catch a collapsed parse.
    caught("floor not enforced",
           min_sizes={"teamchat": 99, "teamserver": 0})
    # run.sh parsing: comment lines cannot fake a compile line,
    # unit-test lines are ignored, continuations join.
    parsed = parse_link_lines(
        "# cc -o teamchat teamchat.c src/db/db.c\n"
        "time cc -O2 -o teamchat teamchat.c \\\n"
        "    src/core/core.c -lsqlite3\n"
        "cc -O2 -o /tmp/form_test tests/api_form_test.c "
        "src/api/form.c\n"
        "cc -O2 -o teamserver teamserver.c src/api/form.c\n")
    if parsed["teamchat"] != [["teamchat.c",
                               "src/core/core.c"]]:
        bad.append("link-line parse wrong: %s" % parsed)
    if parsed["teamserver"] != [["teamserver.c",
                                 "src/api/form.c"]]:
        bad.append("link-line parse wrong: %s" % parsed)
    return bad


def main():
    fails = ["negative control: " + b
             for b in negative_controls()]
    texts = {}
    for path in sorted(ROOT.glob("src/**/*.c")):
        texts[path.relative_to(ROOT).as_posix()] = \
            path.read_text(errors="ignore")
    for entry, _floor in BINARIES.values():
        texts[entry] = (ROOT / entry).read_text(errors="ignore")
    existing = {p.relative_to(ROOT).as_posix()
                for base in ("src", "include")
                for p in (ROOT / base).rglob("*") if p.is_file()}
    sources = parse_link_lines((ROOT / "run.sh").read_text())
    found, stats = check(sources, texts, existing)
    fails += found
    if fails:
        print("arch13-link-closure FAIL")
        for fail in fails:
            print(" -", fail)
        return 1
    print("arch13-link-closure-ok (teamchat %d sources, "
          "teamserver %d sources, linked == include-closure)"
          % (stats["teamchat"], stats["teamserver"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
