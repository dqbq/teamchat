#!/usr/bin/env python3
"""arch-05: entry-point translation-unit symbol guard.

arch-02 pinned the public facade and arch-04 pinned the internal
src/ headers, but the two root entry-point TUs (teamchat.c,
teamserver.c) were scanned by neither. A helper defined there
without `static` exports a link-visible symbol that no header
declares: it can collide with a same-named module function at
link time, and the next engineer cannot discover it through any
header, so it gets re-implemented instead of called. In
teamserver.c the risk is worse because the PAGE string literal
pushes the real code hundreds of lines down, out of casual view.

The contract for an entry-point TU is small and total: it exports
exactly `main`, and every other function definition is `static`.
Anything meant to be shared belongs in a src/ module with a
header, where arch-04's guard owns it.

String and char literals are blanked before parsing, so the PAGE
markup (which contains braces, parens and JS function syntax)
cannot fake or hide a definition. Synthetic negative controls run
first, and per-file floors on the static-definition count keep a
parser collapse from passing vacuously: if the regex stops
matching the shipped tree, the floors fail, not the silence.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# Entry-point TU -> minimum static function definitions expected.
# Floors sit below today's counts (teamchat.c 5, teamserver.c 12)
# so ordinary refactors pass, but a collapsed parse cannot.
ENTRYPOINTS = {
    "teamchat.c": 3,
    "teamserver.c": 8,
}

# A function definition at column 0: optional `static`, a return
# type, a name, a parameter list with no statement punctuation,
# then the opening brace. Parameter lists may span lines.
DEFN = re.compile(
    r"(?m)^(static\s+)?[A-Za-z_][A-Za-z0-9_ \t\*]*?"
    r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;{}]*\)\s*\{",
    re.S)


def blank_literals(text):
    """Blank string/char literal contents, preserving newlines
    and length, so literal text can neither fake a definition at
    column 0 nor hide one behind a brace or quote."""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c in "\"'":
            quote = c
            out.append(c)
            i += 1
            while i < n and text[i] != quote:
                if text[i] == "\\" and i + 1 < n:
                    out.append("  ")
                    i += 2
                    continue
                out.append("\n" if text[i] == "\n" else " ")
                i += 1
            if i < n:
                out.append(quote)
                i += 1
        elif c == "/" and i + 1 < n and text[i + 1] == "*":
            end = text.find("*/", i + 2)
            end = n if end == -1 else end + 2
            out.append("".join(
                "\n" if ch == "\n" else " " for ch in text[i:end]))
            i = end
        elif c == "/" and i + 1 < n and text[i + 1] == "/":
            end = text.find("\n", i)
            end = n if end == -1 else end
            out.append(" " * (end - i))
            i = end
        else:
            out.append(c)
            i += 1
    return "".join(out)


def check(sources, floors=None):
    """sources: {relative path: text}. Returns fail list."""
    floors = floors or {}
    fails = []
    for path in sorted(sources):
        text = blank_literals(sources[path])
        # Preprocessor lines are not definitions.
        text = re.sub(r"(?m)^#.*$", "", text)
        defs = [(bool(m.group(1)), m.group(2))
                for m in DEFN.finditer(text)]
        exported = [name for is_static, name in defs
                    if not is_static]
        statics = [name for is_static, name in defs if is_static]
        for name in exported:
            if name != "main":
                fails.append(
                    "%s exports non-static %s(); entry-point TUs "
                    "export only main -- make it static or move "
                    "it into a src/ module with a header"
                    % (path, name))
        if exported.count("main") != 1:
            fails.append(
                "%s defines main %d times, expected exactly 1"
                % (path, exported.count("main")))
        floor = floors.get(path, 0)
        if len(statics) < floor:
            fails.append(
                "%s: only %d static definitions parsed (floor "
                "%d); parser or file collapsed"
                % (path, len(statics), floor))
    return fails


def self_test():
    """Negative controls: the guard must catch each drift."""
    good = (
        "static const char *PAGE =\n"
        "\"<script>function f(){ return 1; }</script>\\n\"\n"
        "\"int fake_export(void) { return 9; }\\n\";\n"
        "static void helper(int c) { (void)c; }\n"
        "static const char *name_of(int i,\n"
        "                           int j)\n"
        "{\n  (void)i; (void)j; return \"{\"; }\n"
        "int main(int argc, char **argv) {\n"
        "  (void)argc; (void)argv; helper(1); return 0; }\n")
    assert check({"teamserver.c": good}) == [], \
        check({"teamserver.c": good})

    # A non-static helper is an undeclared exported symbol.
    broken = good.replace("static void helper", "void helper")
    assert any("exports non-static helper" in f
               for f in check({"teamserver.c": broken}))

    # A non-static tc_* helper is the arch-04 blind spot exactly.
    broken = good + "int tc_hidden(void) { return 3; }\n"
    assert any("exports non-static tc_hidden" in f
               for f in check({"teamserver.c": broken}))

    # Missing or duplicated main.
    assert any("defines main 0 times" in f for f in check(
        {"teamchat.c": "static void h(void) {}\n"}))
    assert any("defines main 2 times" in f for f in check(
        {"teamchat.c": good + "int main(void) { return 1; }\n"}))

    # Floors catch a collapsed parse.
    assert any("floor" in f for f in check(
        {"teamserver.c": good}, {"teamserver.c": 99}))

    # A typedef and a global are not definitions.
    decls = ("typedef struct { char *p; size_t len; } dyn;\n"
             "static sqlite3 *db;\n" + good)
    assert check({"teamserver.c": decls}) == [], \
        check({"teamserver.c": decls})


def main():
    self_test()
    sources = {}
    for path in ENTRYPOINTS:
        sources[path] = (ROOT / path).read_text()
    fails = check(sources, ENTRYPOINTS)
    if fails:
        print("arch05-entrypoint-symbol-guard FAIL")
        for fail in fails:
            print(" -", fail)
        return 1
    total_static = 0
    for path in sorted(sources):
        text = re.sub(r"(?m)^#.*$", "",
                      blank_literals(sources[path]))
        total_static += sum(1 for m in DEFN.finditer(text)
                            if m.group(1))
    print("arch05-entrypoint-symbol-guard-ok %d entry-point TUs "
          "export only main, %d static helpers"
          % (len(sources), total_static))
    return 0


if __name__ == "__main__":
    sys.exit(main())
