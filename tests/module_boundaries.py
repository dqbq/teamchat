#!/usr/bin/env python3
"""arch-07: module boundary guard. Fails CI if layers leak."""
import pathlib, re, sys
root = pathlib.Path(__file__).resolve().parent.parent
def read(p):
    f = root / p
    return f.read_text(errors="ignore") if f.exists() else ""
def glob_text(pattern):
    return "\n".join(p.read_text(errors="ignore")
                     for p in sorted(root.glob(pattern)) if p.is_file())
fails = []
def forbid(label, text, needles):
    for n in needles:
        if n in text:
            fails.append(f"{label} must not contain {n!r}")
forbid("include/teamchat.h", read("include/teamchat.h"),
       ["sqlite3", "sys/socket", "arpa/inet", "sockaddr"])
forbid("src/db", glob_text("src/db/*"),
       ["core.h", "teamchat.h", "/api/", "text/html", "printf("])
forbid("src/core", glob_text("src/core/*"),
       ["sys/socket", "arpa/inet", "/api/", "text/html", "<script"])
forbid("src/ui+src/design",
       glob_text("src/ui/**/*") + glob_text("src/design/*"),
       ["sqlite3", "SELECT ", "INSERT INTO"])
# arch-07 (0411): security/api/loss grew as real modules after this
# guard was written but were never added to it, so a leak there
# (storage in api, socket in security, env read inside a module)
# would pass CI silently. Entry points own env/socket; modules
# take values and return verdicts. reply_integrity is the one
# security module allowed sqlite3 (it audits stored reply_to);
# that exception is by name, not by layer.
forbid("src/api", glob_text("src/api/*"),
       ["sqlite3", "SELECT ", "INSERT INTO", "core.h", "db.h",
        "sys/socket", "arpa/inet", "getenv", "text/html", "<script"])
forbid("src/loss", glob_text("src/loss/*"),
       ["sqlite3", "SELECT ", "core.h", "db.h", "../api/",
        "../security/", "sys/socket", "arpa/inet", "getenv"])
forbid("src/security", glob_text("src/security/*"),
       ["core.h", "db.h", "../api/", "../ui/", "../design/",
        "sys/socket", "arpa/inet", "getenv", "text/html", "<script"])
# The consttime module (security-01) is the one secret comparison:
# pin its purity so a future edit cannot reintroduce an early-exit
# compare, I/O, or logging beside it, and pin owner_token
# delegating to it instead of comparing inline again. Route/method
# names in route_guard are not secrets and keep strcmp/memcmp.
forbid("src/security/consttime",
       read("src/security/consttime.c") + read("src/security/consttime.h"),
       ["strcmp(", "strncmp(", "memcmp(", "getenv", "fopen", "FILE *"])
if "tc_consttime_equal" not in read("src/security/owner_token.c"):
    fails.append("src/security/owner_token.c must delegate the "
                 "secret compare to tc_consttime_equal")
forbid("src/security/owner_token.c", read("src/security/owner_token.c"),
       ["strcmp(", "strncmp(", "memcmp("])
# arch-08: the entry-owns-env rule above covered api/loss/security
# but not core/db, and the db/core checks named header files
# (core.h, /api/) without pinning cross-layer include paths, so
# core could quietly grow a getenv or an ../api/ include and db
# could include ../security/ while CI stayed green. Entries
# (teamchat.c/teamserver.c) are the only getenv readers today
# (TEAMCHAT_DB, DEFAULT_ROOM, TEAMCHAT_OWNER_TOKEN); core takes
# values, db is the leaf storage layer and includes no sibling
# module at all. Core's allowed downward arrows stay allowed:
# ../db/db.h and ../security/reply_integrity.h are not forbidden.
forbid("src/core", glob_text("src/core/*"),
       ["getenv", "../api/", "../ui/", "../design/"])
forbid("src/db", glob_text("src/db/*"),
       ["getenv", "../core/", "../api/", "../security/",
        "../ui/", "../design/", "../loss/"])
forbid("include/teamchat.h", read("include/teamchat.h"), ["getenv"])
# arch-09: entry points own stdio and the process. Root
# teamchat.c/teamserver.c hold every printf/fprintf/exit/fork/
# socket call; src modules are a library and must only return
# values/verdicts to their caller - a module that prints or
# exits would corrupt CLI/API output and kill its host. The
# checks above only pinned printf( in src/db (as a substring,
# which would also match snprintf). Word boundaries keep
# snprintf/vsnprintf into caller buffers legal while forbidding
# real stdio/process calls in every src layer. Same-line only:
# \s* crossed a newline and matched the comment "early exit\n# (owner_token.c)" in consttime.h - a false positive (CI red).
# Comments are stripped before scanning: prose like "plain socket
# (a proxy...)" in request_line.h is not a call (CI red again).
# Limit: a string literal containing /* or // could hide a call
# after it on that span; no src string does today.
_stdio_process = re.compile(
    r"\b(printf|fprintf|puts|fputs|putchar|perror|exit|_exit|"
    r"abort|system|popen|fork|socket|fopen)[ \t]*\(|\b(stdout|stderr)\b")
def _strip_c_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)
for _layer in ("api", "core", "db", "loss", "security"):
    for _m in sorted(set(_stdio_process.findall(
            _strip_c_comments(glob_text(f"src/{_layer}/*"))))):
        _name = _m[0] or _m[1]
        fails.append(f"src/{_layer} must not use {_name} "
                     "(entry points own stdio/process)")
# arch-10: shape guard. The layer checks above name known layers,
# so a brand-new src/<layer>/, a stray file directly under src/,
# a third root .c, an unpaired module, or a unity-build
# #include "*.c" would all pass CI silently while breaking the
# organized library/module contract. Pin the shape: known layers
# only, modules paired .c/.h in their layer, entries are the only
# root C files, and implementation files are never included.
# Named exceptions: src/core/teamchat.c implements the public
# include/teamchat.h facade, and src/security/escape_js.h is a
# header-only module. Comments are stripped before the include
# scan so prose naming a .c file is not a false positive.
_known_layers = {"api", "core", "db", "design", "loss",
                 "security", "ui"}
for _entry in sorted((root / "src").iterdir()):
    if _entry.is_file():
        fails.append(f"src/{_entry.name} is a stray file; "
                     "modules live in src/<layer>/")
    elif _entry.name not in _known_layers:
        fails.append(f"src/{_entry.name}/ is an unknown layer; "
                     "add it to the boundary contract first")
for _entry in sorted(root.glob("*.c")):
    if _entry.name not in ("teamchat.c", "teamserver.c"):
        fails.append(f"{_entry.name} is a root C file; only the "
                     "teamchat.c/teamserver.c entries live at root")
for _entry in sorted(root.glob("*.h")):
    fails.append(f"{_entry.name} is a root header; public headers "
                 "live in include/, private ones in src/<layer>/")
_c_include = re.compile(r'#[ \t]*include[ \t]*["<][^">]*\.c[">]')
_scan = (sorted(root.glob("src/**/*.c"))
         + sorted(root.glob("src/**/*.h"))
         + sorted(root.glob("include/*.h"))
         + [root / "teamchat.c", root / "teamserver.c"])
for _p in _scan:
    if _c_include.search(
            _strip_c_comments(_p.read_text(errors="ignore"))):
        fails.append(f"{_p.relative_to(root).as_posix()} includes "
                     "a .c file; include the module header instead")
_impl_only = {"src/core/teamchat.c"}
_header_only = {"src/security/escape_js.h"}
for _layer in ("api", "core", "db", "loss", "security"):
    for _p in sorted((root / "src" / _layer).glob("*.c")):
        _rel = _p.relative_to(root).as_posix()
        if _rel not in _impl_only and not _p.with_suffix(".h").exists():
            fails.append(f"{_rel} has no paired .h in src/{_layer}/")
    for _p in sorted((root / "src" / _layer).glob("*.h")):
        _rel = _p.relative_to(root).as_posix()
        if _rel not in _header_only and not _p.with_suffix(".c").exists():
            fails.append(f"{_rel} has no paired .c in src/{_layer}/")
if fails:
    print("module-boundaries FAIL")
    for f in fails: print(" -", f)
    sys.exit(1)
print("module-boundaries-ok")
