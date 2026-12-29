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
if fails:
    print("module-boundaries FAIL")
    for f in fails: print(" -", f)
    sys.exit(1)
print("module-boundaries-ok")
