#!/usr/bin/env python3
"""arch-02: public-header completeness + version guard.

The facade (include/teamchat.h) grew to 0.20.0 through many parallel
arch slices, each bumping the minor version by hand. Two drifts then
pass CI silently today:

* a tc_* function declared in the public header but never defined in
  src/core/teamchat.c (consumers compile, then fail to link -- and
  header_test only links the functions it happens to call), or the
  reverse, a definition with no public declaration;
* TC_VERSION_STRING disagreeing with the MAJOR/MINOR/PATCH macros
  (header_test compares tc_version_string() against the string macro
  only, so a stale string beside fresh macros looks consistent).

This guard pins both, bidirectionally, and proves itself on synthetic
negative controls before trusting the real files, so a parser collapse
cannot turn it into a vacuous pass.
"""
import pathlib
import re
import sys
from collections import Counter

ROOT = pathlib.Path(__file__).resolve().parent.parent

# Return types the public API uses. A future slice returning a new
# type must extend this list in the same commit; until it does, its
# definition is unparsed too, so the count floor below is the backstop
# that keeps a missed pair from shrinking the checked surface.
RET = r"(?:tc_error|void|const\s+char\s*\*|long|int|size_t|bool)"
DECL = re.compile(
    r"(?m)^" + RET + r"\s*(tc_[a-z0-9_]+)\s*\([^;{}]*\)\s*;", re.S)
DEFN = re.compile(
    r"(?m)^" + RET + r"\s*(tc_[a-z0-9_]+)\s*\([^;{}]*\)\s*\{", re.S)

# The facade only grows additively within a major version; a parse
# finding far fewer names than the shipped surface means the parser,
# not the API, broke. 34 names at 0.20.0.
MIN_PUBLIC_FUNCTIONS = 30


def strip_comments(text):
    return re.sub(r"/\*.*?\*/", "", text, flags=re.S)


def version_fails(header):
    fails = []
    parts = {}
    for name in ("MAJOR", "MINOR", "PATCH"):
        m = re.search(r"(?m)^#define\s+TC_VERSION_" + name +
                      r"\s+(\d+)\s*$", header)
        if not m:
            fails.append("TC_VERSION_%s macro missing or not a plain "
                         "non-negative integer" % name)
        else:
            parts[name] = int(m.group(1))
    m = re.search(r'(?m)^#define\s+TC_VERSION_STRING\s+"([^"]*)"\s*$',
                  header)
    if not m:
        fails.append("TC_VERSION_STRING macro missing")
    elif len(parts) == 3:
        want = "%d.%d.%d" % (parts["MAJOR"], parts["MINOR"],
                             parts["PATCH"])
        if m.group(1) != want:
            fails.append("TC_VERSION_STRING %r disagrees with macros "
                         "%s" % (m.group(1), want))
    return fails


def check(header, impl):
    fails = version_fails(header)
    if "#ifndef TEAMCHAT_H" not in header:
        fails.append("include guard TEAMCHAT_H missing")
    declared = DECL.findall(strip_comments(header))
    defined = DEFN.findall(strip_comments(impl))
    for label, names in (("declared", declared), ("defined", defined)):
        dupes = sorted(n for n, c in Counter(names).items() if c > 1)
        if dupes:
            fails.append("%s more than once: %s"
                         % (label, ", ".join(dupes)))
    for name in sorted(set(declared) - set(defined)):
        fails.append("%s declared in include/teamchat.h but not "
                     "defined in src/core/teamchat.c" % name)
    for name in sorted(set(defined) - set(declared)):
        fails.append("%s defined in src/core/teamchat.c but not "
                     "declared in include/teamchat.h" % name)
    if len(set(declared)) < MIN_PUBLIC_FUNCTIONS:
        fails.append("only %d public functions parsed (floor %d); "
                     "parser or API surface collapsed"
                     % (len(set(declared)), MIN_PUBLIC_FUNCTIONS))
    return fails


def self_test():
    """Negative controls: the guard must catch each drift it claims."""
    good_header = (
        "#ifndef TEAMCHAT_H\n#define TEAMCHAT_H\n"
        "#define TC_VERSION_MAJOR 1\n"
        "#define TC_VERSION_MINOR 2\n"
        "#define TC_VERSION_PATCH 3\n"
        '#define TC_VERSION_STRING "1.2.3"\n'
        + "".join("tc_error tc_fn_%d(tc_handle *h);\n" % i
                  for i in range(MIN_PUBLIC_FUNCTIONS))
        + "const char *tc_version_string(void);\n#endif\n")
    good_impl = "".join(
        "tc_error tc_fn_%d(tc_handle *h) { (void)h; return TC_OK; }\n"
        % i for i in range(MIN_PUBLIC_FUNCTIONS))
    good_impl += ('const char *tc_version_string(void) '
                  '{ return TC_VERSION_STRING; }\n')
    assert check(good_header, good_impl) == [], \
        check(good_header, good_impl)

    # Declared but never defined.
    broken = good_header.replace(
        "#endif", "tc_error tc_ghost(tc_handle *h);\n#endif")
    assert any("tc_ghost" in f for f in check(broken, good_impl))

    # Defined but never declared.
    broken_impl = good_impl + \
        "tc_error tc_hidden(tc_handle *h) { return TC_OK; }\n"
    assert any("tc_hidden" in f
               for f in check(good_header, broken_impl))

    # Stale version string beside fresh macros.
    stale = good_header.replace('"1.2.3"', '"1.2.2"')
    assert any("TC_VERSION_STRING" in f
               for f in check(stale, good_impl))

    # Duplicate declaration.
    dup = good_header.replace(
        "#endif", "tc_error tc_fn_0(tc_handle *h);\n#endif")
    assert any("more than once" in f for f in check(dup, good_impl))

    # Callback typedefs and struct fields are not functions: they
    # must not be parsed as declarations needing a definition.
    with_cb = good_header.replace(
        "#endif",
        "typedef int (*tc_thing_cb)(void *ctx, long id);\n#endif")
    assert check(with_cb, good_impl) == [], check(with_cb, good_impl)


def main():
    self_test()
    header = (ROOT / "include" / "teamchat.h").read_text()
    impl = (ROOT / "src" / "core" / "teamchat.c").read_text()
    fails = check(header, impl)
    if fails:
        print("arch02-header-completeness FAIL")
        for fail in fails:
            print(" -", fail)
        return 1
    count = len(set(DECL.findall(strip_comments(header))))
    version = re.search(r'TC_VERSION_STRING\s+"([^"]*)"',
                        header).group(1)
    print("arch02-header-completeness-ok %s %d public functions"
          % (version, count))
    return 0


if __name__ == "__main__":
    sys.exit(main())
