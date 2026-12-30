#!/usr/bin/env python3
"""arch-11: include-graph guard.

arch-10 pinned module *shape* (known layers, paired .c/.h, no
#include "*.c") and module_boundaries.py pins layer content by
substring, but neither pins how modules actually include each
other. Today the tree happens to obey a stricter contract that
nothing machine-checks:

* every paired src/**/*.c includes its own header FIRST, so the
  header is proven self-contained in its own translation unit
  instead of only compiling because some other header happened
  to be included before it (the facade src/core/teamchat.c
  includes the public "teamchat.h" first);
* no src/**/*.h and not include/teamchat.h includes a quoted
  project header -- headers are leaves over system/sqlite
  headers only, so coupling between modules is visible in the
  .c files, never hidden inside a header;
* the module include graph (A.c includes B.h => A -> B) is
  acyclic. A within-layer cycle such as form <-> room_param
  would pass every existing guard green while making the two
  modules impossible to build, test, or extract separately;
* no translation unit includes the same header twice, which is
  dead weight that hides which include is load-bearing.

Comments are stripped before scanning so prose naming an
include is not a false positive. Synthetic negative controls
run first, so a parser collapse cannot turn this into a
vacuous pass, and floors on module/header/edge counts keep a
collapsed glob from passing silently.
"""
import pathlib
import posixpath
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# Floors sit below today's counts (38 src modules, 39 src
# headers, 7 cross-module edges) so ordinary growth passes,
# but a collapsed glob or mass deletion cannot pass silently.
MIN_MODULES = 30
MIN_HEADERS = 30
MIN_EDGES = 4

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"]+)[>"]',
                     re.M)


def strip_c_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def includes_of(text):
    """[(quote, target), ...] in source order, comments gone."""
    return INCLUDE.findall(strip_c_comments(text))


def first_include_ok(incs, want):
    return bool(incs) and incs[0] == ('"', want)


def quoted_includes(incs):
    return [target for quote, target in incs if quote == '"']


def duplicate_includes(incs):
    seen, dupes = set(), []
    for inc in incs:
        if inc in seen and inc not in dupes:
            dupes.append(inc)
        seen.add(inc)
    return dupes


def find_cycle(graph):
    """One cycle as a node list, or None if the graph is a DAG."""
    WHITE, GREY, BLACK = 0, 1, 2
    colour = {node: WHITE for node in graph}
    stack = []

    def visit(node):
        colour[node] = GREY
        stack.append(node)
        for nxt in sorted(graph.get(node, ())):
            if nxt not in colour:
                colour[nxt] = WHITE
            if colour[nxt] == GREY:
                return stack[stack.index(nxt):] + [nxt]
            if colour[nxt] == WHITE:
                found = visit(nxt)
                if found:
                    return found
        stack.pop()
        colour[node] = BLACK
        return None

    for node in sorted(graph):
        if colour[node] == WHITE:
            found = visit(node)
            if found:
                return found
    return None


def negative_controls():
    """Each check must catch its synthetic violation."""
    bad = []
    if first_include_ok([('"', "other.h"), ('"', "form.h")], "form.h"):
        bad.append("first-include check missed a late own header")
    if first_include_ok([], "form.h"):
        bad.append("first-include check passed a TU with no includes")
    if not first_include_ok([('"', "form.h"), ("<", "string.h")],
                            "form.h"):
        bad.append("first-include check rejected a good TU")
    if quoted_includes([("<", "stddef.h"), ('"', "form.h")]) != ["form.h"]:
        bad.append("quoted-include check missed a project header")
    if quoted_includes([("<", "sqlite3.h")]):
        bad.append("quoted-include check flagged a system header")
    if duplicate_includes([('"', "form.h"), ("<", "string.h"),
                            ('"', "form.h")]) != [('"', "form.h")]:
        bad.append("duplicate check missed a repeated include")
    if duplicate_includes([('"', "form.h"), ("<", "string.h")]):
        bad.append("duplicate check flagged distinct includes")
    if find_cycle({"a": {"b"}, "b": {"a"}}) is None:
        bad.append("cycle check missed a two-module cycle")
    if find_cycle({"a": {"a"}}) is None:
        bad.append("cycle check missed a self-loop")
    if find_cycle({"a": {"b"}, "b": {"c"}, "c": set()}) is not None:
        bad.append("cycle check flagged a DAG")
    if includes_of('/* #include "fake.h" */\n#include "real.h"\n') \
            != [('"', "real.h")]:
        bad.append("comment stripping let a prose include through")
    return bad


def module_node(rel_posix):
    """src/api/form.c -> src/api/form; include/teamchat.h stays."""
    return rel_posix.rsplit(".", 1)[0]


def resolve_edge(c_rel, target):
    """Node a quoted include in c_rel points at, or None if the
    target is not a project header this guard can place."""
    if not target.endswith(".h"):
        return None
    joined = posixpath.normpath(
        posixpath.join(posixpath.dirname(c_rel), target))
    if (ROOT / (joined + "")).is_file():
        return module_node(joined)
    public = posixpath.join("include", posixpath.basename(target))
    if (ROOT / public).is_file():
        return module_node(public)
    return module_node(joined)


def main():
    fails = ["negative control: " + b for b in negative_controls()]

    src_c = sorted(p for p in ROOT.glob("src/**/*.c") if p.is_file())
    src_h = sorted(p for p in ROOT.glob("src/**/*.h") if p.is_file())
    if len(src_c) < MIN_MODULES:
        fails.append(f"only {len(src_c)} src modules found "
                     f"(floor {MIN_MODULES}); glob collapsed?")
    if len(src_h) < MIN_HEADERS:
        fails.append(f"only {len(src_h)} src headers found "
                     f"(floor {MIN_HEADERS}); glob collapsed?")

    graph = {}
    edges = 0
    for path in src_c:
        rel = path.relative_to(ROOT).as_posix()
        incs = includes_of(path.read_text(errors="ignore"))
        want = "teamchat.h" if rel == "src/core/teamchat.c" \
            else path.name[:-2] + ".h"
        if not first_include_ok(incs, want):
            got = incs[0][1] if incs else "<none>"
            fails.append(f"{rel} first include is {got!r}, want "
                         f"its own header {want!r} first so the "
                         "header is proven self-contained")
        node = module_node(rel)
        graph.setdefault(node, set())
        for target in quoted_includes(incs):
            dest = resolve_edge(rel, target)
            if dest is None or dest == node:
                continue
            if dest not in graph[node]:
                edges += 1
            graph[node].add(dest)
            graph.setdefault(dest, set())

    for path in src_h + [ROOT / "include" / "teamchat.h"]:
        rel = path.relative_to(ROOT).as_posix()
        for target in quoted_includes(
                includes_of(path.read_text(errors="ignore"))):
            fails.append(f"{rel} includes project header "
                         f"{target!r}; headers are leaves over "
                         "system/sqlite headers only, module "
                         "coupling belongs in the .c file")

    for path in src_c + src_h + [ROOT / "include" / "teamchat.h",
                                 ROOT / "teamchat.c",
                                 ROOT / "teamserver.c"]:
        rel = path.relative_to(ROOT).as_posix()
        incs = includes_of(path.read_text(errors="ignore"))
        for quote, target in duplicate_includes(incs):
            fails.append(f"{rel} includes {quote}{target} twice; "
                         "one include, in one place")

    if edges < MIN_EDGES:
        fails.append(f"only {edges} cross-module include edges "
                     f"found (floor {MIN_EDGES}); parser collapsed?")
    cycle = find_cycle(graph)
    if cycle:
        fails.append("module include cycle: " + " -> ".join(cycle) +
                     "; break it so modules stay separately "
                     "buildable")

    if fails:
        print("arch11-include-graph FAIL")
        for fail in fails:
            print(" -", fail)
        return 1
    print(f"arch11-include-graph-ok ({len(src_c)} modules, "
          f"{len(src_h)} headers, {edges} edges, acyclic)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
