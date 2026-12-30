#!/usr/bin/env python3
"""arch-07: module boundary guard. Fails CI if layers leak."""
import pathlib, sys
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
if fails:
    print("module-boundaries FAIL")
    for f in fails: print(" -", f)
    sys.exit(1)
print("module-boundaries-ok")
