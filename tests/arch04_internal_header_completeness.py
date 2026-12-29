#!/usr/bin/env python3
"""arch-04: internal-header completeness guard.

arch-02 pinned the public facade (include/teamchat.h declared ==
src/core/teamchat.c defined). The internal module headers under
src/ have the same drift risk, only worse because nobody outside
the tree sees them:

* a tc_* function declared in src/<module>/<module>.h but never
  defined in any src/**/*.c -- the first caller to use it gets a
  link error, long after the declaring slice merged green;
* a non-static tc_* definition in src/ declared in no header at
  all -- invisible to sibling modules, so the next engineer
  re-implements it instead of calling it;
* the same name declared in two internal headers, or declared
  both internally and in the public facade, so which contract
  wins depends on include order;
* an internal header with no include guard, or two headers
  sharing one guard macro (the second include silently vanishes).

Definitions of public-facade functions (declared in
include/teamchat.h, defined in src/core/teamchat.c) are exempt
from the internal-declaration requirement: arch-02's guard owns
that surface. Static helpers are not module API and are ignored
(two modules each have a static tc_len today). A header that
declares no functions at all is legitimate -- escape_js.h is a
macro-only header -- so the floors below are on the whole tree,
never per header.

An explicit allowlist mechanism exists for the day an internal
declaration is legitimately conditional (platform/test-only):
name -> reason, in ALLOWLIST below. The guard fails on a stale
entry (the name no longer needs excusing) and on a missing
reason, so the list cannot rot into a blanket pass.

Synthetic negative controls run first, so a parser collapse
cannot turn this into a vacuous pass.
"""
import pathlib
import re
import sys
from collections import Counter

ROOT = pathlib.Path(__file__).resolve().parent.parent

# name -> reason. Empty today: every internal declaration is
# defined and every internal definition is declared.
ALLOWLIST = {}

# The internal surface only grows as modules are added; a parse
# finding far fewer names/headers than the shipped tree means
# the parser, not the code, broke. 19 headers / 56 functions
# at the time of writing.
MIN_HEADERS = 15
MIN_DECLARED = 50

# Return types internal modules use. A future module returning a
# new type must extend this list in the same commit; until it
# does, its definition is unparsed too, so the floors above are
# the backstop that keeps a missed pair from shrinking the
# checked surface. Generic tc_* covers tc_error, tc_loss,
# tc_page_state, tc_owner_decision and friends.
RET = (r"(?:enum\s+tc_[a-z0-9_]+|const\s+char\s*\*|char\s*\*|"
       r"void|int|long|unsigned|size_t|bool|tc_[a-z0-9_]+)")
DECL = re.compile(
    r"(?m)^" + RET + r"\s*(tc_[a-z0-9_]+)\s*\([^;{}]*\)\s*;", re.S)
DEFN = re.compile(
    r"(?m)^" + RET + r"\s*(tc_[a-z0-9_]+)\s*\([^;{}]*\)\s*\{", re.S)
GUARD = re.compile(r"(?m)^#ifndef\s+([A-Z][A-Z0-9_]*)\s*\n"
                   r"#define\s+\1\s*$")


def strip_comments(text):
    return re.sub(r"/\*.*?\*/", "", text, flags=re.S)


def check(headers, impls, public_text, allowlist=None,
          min_headers=0, min_declared=0):
    """headers/impls: {relative path: text}. Returns fail list."""
    allowlist = allowlist or {}
    fails = []

    if len(headers) < min_headers:
        fails.append("only %d internal headers found (floor %d); "
                     "glob or tree collapsed"
                     % (len(headers), min_headers))

    # Include guards: present, and unique across headers.
    guards = {}
    for path in sorted(headers):
        m = GUARD.search(headers[path])
        if not m:
            fails.append("%s has no matching #ifndef/#define "
                         "include guard" % path)
        elif m.group(1) in guards:
            fails.append("%s and %s share include guard %s; the "
                         "second include would silently vanish"
                         % (guards[m.group(1)], path, m.group(1)))
        else:
            guards[m.group(1)] = path

    declared = []          # (name, header path)
    for path in sorted(headers):
        for name in DECL.findall(strip_comments(headers[path])):
            declared.append((name, path))
    defined = []           # (name, impl path)
    for path in sorted(impls):
        for name in DEFN.findall(strip_comments(impls[path])):
            defined.append((name, path))
    public = set(DECL.findall(strip_comments(public_text)))

    decl_names = [n for n, _ in declared]
    def_names = [n for n, _ in defined]
    if len(set(decl_names)) < min_declared:
        fails.append("only %d internal functions parsed (floor "
                     "%d); parser or surface collapsed"
                     % (len(set(decl_names)), min_declared))

    for name, count in sorted(Counter(decl_names).items()):
        if count > 1:
            where = ", ".join(p for n, p in declared if n == name)
            fails.append("%s declared %d times internally (%s)"
                         % (name, count, where))
    for name, count in sorted(Counter(def_names).items()):
        if count > 1:
            where = ", ".join(p for n, p in defined if n == name)
            fails.append("%s defined %d times (%s)"
                         % (name, count, where))

    decl_set, def_set = set(decl_names), set(def_names)
    for name in sorted(decl_set & public):
        fails.append("%s declared both internally and in "
                     "include/teamchat.h; pick one contract" % name)

    # Names that genuinely need an allowlist excuse right now.
    excusable = (decl_set - def_set) | (def_set - decl_set - public)
    for name in sorted(excusable - set(allowlist)):
        if name in decl_set:
            where = ", ".join(p for n, p in declared if n == name)
            fails.append("%s declared in %s but defined in no "
                         "src/**/*.c" % (name, where))
        else:
            where = ", ".join(p for n, p in defined if n == name)
            fails.append("%s defined in %s but declared in no "
                         "internal or public header" % (name, where))
    for name, reason in sorted(allowlist.items()):
        if not reason or len(reason.strip()) < 10:
            fails.append("allowlist entry %s has no real reason"
                         % name)
        if name not in excusable:
            fails.append("allowlist entry %s is stale: it no "
                         "longer excuses anything, remove it"
                         % name)
    return fails


def self_test():
    """Negative controls: the guard must catch each drift."""
    hdr = ("#ifndef TC_X_H\n#define TC_X_H\n"
           "int tc_a(void);\n"
           "char *tc_b(int x);\n"
           "enum tc_x_verdict tc_c(const char *s);\n"
           "#endif\n")
    macro_hdr = ("#ifndef TC_MACRO_H\n#define TC_MACRO_H\n"
                 '#define TC_SNIPPET "const esc = 1;"\n'
                 "#endif\n")
    impl = ("int tc_a(void) { return 1; }\n"
            "char *tc_b(int x)\n{\n  (void)x;\n  return 0;\n}\n"
            "enum tc_x_verdict tc_c(const char *s) "
            "{ (void)s; return 0; }\n"
            # Static helpers are not module API, even tc_-named
            # and duplicated across translation units.
            "static size_t tc_len(const char *s) { return 0; }\n")
    impl2 = ("static size_t tc_len(const char *s) { return 1; }\n"
             # Public-facade definition: declared in the public
             # header, exempt from internal declaration.
             "int tc_pub(void) { return 2; }\n")
    public = "int tc_pub(void);\n"
    headers = {"src/x/x.h": hdr, "src/x/macro.h": macro_hdr}
    impls = {"src/x/x.c": impl, "src/core/teamchat.c": impl2}
    assert check(headers, impls, public) == [], \
        check(headers, impls, public)

    # Declared but never defined.
    broken = dict(headers)
    broken["src/x/x.h"] = hdr.replace(
        "#endif", "int tc_ghost(void);\n#endif")
    assert any("tc_ghost" in f
               for f in check(broken, impls, public))

    # Defined but declared nowhere.
    broken_impls = dict(impls)
    broken_impls["src/x/x.c"] = impl + \
        "int tc_hidden(void) { return 3; }\n"
    assert any("tc_hidden" in f
               for f in check(headers, broken_impls, public))

    # Same name declared in two internal headers.
    dup = dict(headers)
    dup["src/x/macro.h"] = macro_hdr.replace(
        "#endif", "int tc_a(void);\n#endif")
    assert any("tc_a declared 2 times" in f
               for f in check(dup, impls, public))

    # Same name defined twice.
    dup_impls = dict(impls)
    dup_impls["src/core/teamchat.c"] = impl2 + \
        "int tc_a(void) { return 9; }\n"
    assert any("tc_a defined 2 times" in f
               for f in check(headers, dup_impls, public))

    # Declared both internally and publicly.
    assert any("both internally and" in f
               for f in check(headers, impls,
                              public + "int tc_a(void);\n"))

    # Missing include guard, and two headers sharing one.
    noguard = dict(headers)
    noguard["src/x/x.h"] = hdr.replace(
        "#ifndef TC_X_H\n#define TC_X_H\n", "")
    assert any("include guard" in f
               for f in check(noguard, impls, public))
    shared = dict(headers)
    shared["src/x/macro.h"] = macro_hdr.replace("TC_MACRO_H",
                                                "TC_X_H")
    assert any("share include guard" in f
               for f in check(shared, impls, public))

    # Allowlist excuses a genuinely conditional declaration,
    # but a stale entry or a reasonless entry fails.
    ghost = dict(headers)
    ghost["src/x/x.h"] = hdr.replace(
        "#endif", "int tc_platform_only(void);\n#endif")
    assert check(ghost, impls, public,
                 {"tc_platform_only":
                  "defined only in the platform build"}) == []
    assert any("stale" in f
               for f in check(headers, impls, public,
                              {"tc_a": "no longer needed here"}))
    assert any("no real reason" in f
               for f in check(ghost, impls, public,
                              {"tc_platform_only": "x"}))

    # Callback typedefs are not function declarations.
    with_cb = dict(headers)
    with_cb["src/x/x.h"] = hdr.replace(
        "#endif",
        "typedef int (*tc_thing_cb)(void *ctx, long id);\n#endif")
    assert check(with_cb, impls, public) == [], \
        check(with_cb, impls, public)

    # Floors catch a collapsed parse.
    assert any("floor" in f
               for f in check(headers, impls, public,
                              min_headers=99))
    assert any("floor" in f
               for f in check(headers, impls, public,
                              min_declared=99))


def main():
    self_test()
    headers = {}
    for path in sorted(ROOT.glob("src/**/*.h")):
        headers[str(path.relative_to(ROOT))] = path.read_text()
    impls = {}
    for path in sorted(ROOT.glob("src/**/*.c")):
        impls[str(path.relative_to(ROOT))] = path.read_text()
    public_text = (ROOT / "include" / "teamchat.h").read_text()
    fails = check(headers, impls, public_text, ALLOWLIST,
                  MIN_HEADERS, MIN_DECLARED)
    if fails:
        print("arch04-internal-header-completeness FAIL")
        for fail in fails:
            print(" -", fail)
        return 1
    count = len({name for text in headers.values()
                 for name in DECL.findall(strip_comments(text))})
    print("arch04-internal-header-completeness-ok %d headers "
          "%d internal functions" % (len(headers), count))
    return 0


if __name__ == "__main__":
    sys.exit(main())
