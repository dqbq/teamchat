#!/usr/bin/env python3
"""arch-12: layer-direction guard for quoted includes.

arch-11 pins the include graph's shape (own header first, leaf
headers, acyclic, no duplicates) and module_boundaries.py pins
layer content by substring, but neither pins the *direction* of
a cross-layer arrow. The substring checks have holes a real
include walks through green today: src/security/x.c including
"../db/backup.h" contains no forbidden "db.h", src/api/x.c
including "../security/consttime.h" is forbidden by nothing,
and src/core/x.c including "../loss/loss.h" or a second
security header beside reply_integrity would pass every guard
while quietly coupling layers that must stay separately
buildable. An acyclic wrong-direction arrow is still wrong.

The contract, machine-checked over every quoted include in
src/**/*.c and the two root entries:

* a src module includes a sibling by bare name ("form.h") --
  same layer only, in canonical form, no ./ or ../../ detours;
* the only cross-layer arrows are core -> db and the single
  named exception core -> security/reply_integrity.h (it audits
  stored reply_to; core calls it, nothing else crosses);
* the public "teamchat.h" is included only by the facade
  src/core/teamchat.c and the CLI entry teamchat.c;
* an entry includes internal headers only as
  "src/<layer>/<name>.h" for a known C layer (api, core, db,
  loss, security) -- never ui/design, never a bare internal
  name that depends on the compiler's search path;
* every quoted include resolves to a file that exists, so a
  staged module cannot name a header nobody wrote.

A new legitimate arrow joins ALLOWED_CROSS (or the public
allowlist) in the same push that creates it, with the reason
in docs/architecture/c-modules.md. Comments are stripped
before scanning. Synthetic negative controls run first, and
floors on includer/include/cross counts keep a collapsed glob
from passing silently.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# Floors sit below today's counts (41 src modules + 2 entries,
# 85 quoted includes, 3 cross/public arrows) so ordinary growth
# passes, but a collapsed glob cannot pass silently.
MIN_INCLUDERS = 35
MIN_INCLUDES = 60
MIN_CROSS = 2

C_LAYERS = {"api", "core", "db", "loss", "security"}
ENTRIES = {"teamchat.c", "teamserver.c"}
PUBLIC_INCLUDERS = {"teamchat.c", "src/core/teamchat.c"}
# (from layer, to layer) -> only these header names may cross,
# or None for any header in the target layer.
ALLOWED_CROSS = {
    ("core", "db"): None,
    ("core", "security"): {"reply_integrity.h"},
}

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.M)
BARE = re.compile(r"^[a-z0-9_]+\.h$")
CROSS = re.compile(r"^\.\./([a-z]+)/([a-z0-9_]+\.h)$")
ENTRY = re.compile(r"^src/([a-z]+)/([a-z0-9_]+\.h)$")


def strip_c_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def quoted_includes(text):
    return INCLUDE.findall(strip_c_comments(text))


def check(includers, existing, min_includers=0, min_includes=0,
          min_cross=0):
    """includers: {relative path: text}; existing: set of
    relative paths in the tree. Returns (fails, stats)."""
    fails = []
    total = 0
    cross = 0
    if len(includers) < min_includers:
        fails.append(f"only {len(includers)} includers found "
                     f"(floor {min_includers}); glob collapsed?")
    for rel in sorted(includers):
        for target in quoted_includes(includers[rel]):
            total += 1
            if target == "teamchat.h":
                cross += 1
                if rel not in PUBLIC_INCLUDERS:
                    fails.append(
                        f"{rel} includes public \"teamchat.h\"; "
                        "only the facade and the CLI entry may, "
                        "internal modules use their own headers")
                elif "include/teamchat.h" not in existing:
                    fails.append(f"{rel} includes \"teamchat.h\" "
                                 "but include/teamchat.h is gone")
                continue
            if rel in ENTRIES:
                m = ENTRY.match(target)
                if not m or m.group(1) not in C_LAYERS:
                    fails.append(
                        f"{rel} includes {target!r}; entries name "
                        "internal headers as src/<layer>/<name>.h "
                        "for a known C layer (api/core/db/loss/"
                        "security), never ui/design or a bare name")
                elif target not in existing:
                    fails.append(f"{rel} includes {target!r}, "
                                 "which does not exist")
                continue
            parts = rel.split("/")
            if len(parts) != 3 or parts[0] != "src" \
                    or parts[1] not in C_LAYERS:
                fails.append(f"{rel} is not a src/<layer> module; "
                             "the direction contract cannot place it")
                continue
            layer = parts[1]
            if BARE.match(target):
                want = f"src/{layer}/{target}"
                if want not in existing:
                    fails.append(f"{rel} includes {target!r}, but "
                                 f"{want} does not exist")
                continue
            m = CROSS.match(target)
            if not m:
                fails.append(
                    f"{rel} includes {target!r}; a src module "
                    "names a sibling bare (\"form.h\") or crosses "
                    "as ../<layer>/<name>.h, no other spelling")
                continue
            cross += 1
            dest_layer, name = m.group(1), m.group(2)
            if dest_layer == layer:
                fails.append(
                    f"{rel} includes same-layer {target!r} by "
                    "path; name a sibling bare so the layer is "
                    "visible at a glance")
                continue
            allowed = ALLOWED_CROSS.get((layer, dest_layer),
                                        "forbidden")
            if allowed == "forbidden":
                fails.append(
                    f"{rel} crosses {layer} -> {dest_layer} via "
                    f"{target!r}; that arrow is not in the "
                    "contract (core -> db, core -> "
                    "security/reply_integrity.h only) -- join "
                    "ALLOWED_CROSS and c-modules.md in the same "
                    "push if it is legitimate")
            elif allowed is not None and name not in allowed:
                fails.append(
                    f"{rel} crosses {layer} -> {dest_layer} via "
                    f"{target!r}; only {sorted(allowed)} may "
                    "cross that arrow")
            elif f"src/{dest_layer}/{name}" not in existing:
                fails.append(f"{rel} includes {target!r}, which "
                             "does not exist")
    if total < min_includes:
        fails.append(f"only {total} quoted includes found "
                     f"(floor {min_includes}); parser collapsed?")
    if cross < min_cross:
        fails.append(f"only {cross} cross/public arrows found "
                     f"(floor {min_cross}); parser collapsed?")
    return fails, (len(includers), total, cross)


def negative_controls():
    """Each check must catch its synthetic violation, and the
    legitimate arrows of today's tree must pass."""
    existing = {
        "include/teamchat.h",
        "src/api/form.h", "src/api/room_param.h",
        "src/core/core.h", "src/db/db.h", "src/db/backup.h",
        "src/loss/loss.h", "src/security/consttime.h",
        "src/security/owner_token.h",
        "src/security/reply_integrity.h",
    }
    good = {
        "teamchat.c": '#include "src/db/db.h"\n'
                      '#include "teamchat.h"\n',
        "teamserver.c": '#include "src/api/form.h"\n',
        "src/api/room_param.c": '#include "room_param.h"\n'
                                '#include "form.h"\n',
        "src/core/core.c": '#include "core.h"\n'
                           '#include "../security/'
                           'reply_integrity.h"\n',
        "src/core/teamchat.c": '#include "teamchat.h"\n'
                               '#include "core.h"\n'
                               '#include "../db/db.h"\n',
        "src/security/owner_token.c": '#include "owner_token.h"\n'
                                      '#include "consttime.h"\n',
        # Prose naming an include is not an include.
        "src/loss/loss.c": '/* #include "../db/db.h" */\n'
                           '#include "loss.h"\n',
    }
    bad = []
    fails, _ = check(good, existing)
    if fails:
        bad.append(f"good tree rejected: {fails}")

    def caught(label, rel, text):
        tree = dict(good)
        tree[rel] = text
        fails, _ = check(tree, existing)
        if not any(rel in f for f in fails):
            bad.append(f"{label} not caught")

    # The substring holes this guard exists to close.
    caught("security -> db/backup.h", "src/security/owner_token.c",
           '#include "owner_token.h"\n#include "../db/backup.h"\n')
    caught("api -> security/consttime.h", "src/api/room_param.c",
           '#include "room_param.h"\n'
           '#include "../security/consttime.h"\n')
    caught("core -> loss", "src/core/core.c",
           '#include "core.h"\n#include "../loss/loss.h"\n')
    caught("core -> security beyond reply_integrity",
           "src/core/core.c",
           '#include "core.h"\n#include "../security/'
           'owner_token.h"\n')
    caught("db -> core", "src/db/db.c",
           '#include "db.h"\n#include "../core/core.h"\n')
    caught("public header from a module", "src/api/room_param.c",
           '#include "room_param.h"\n#include "teamchat.h"\n')
    caught("entry -> ui layer", "teamserver.c",
           '#include "src/ui/page.h"\n')
    caught("entry bare internal name", "teamserver.c",
           '#include "form.h"\n')
    caught("entry missing header", "teamserver.c",
           '#include "src/api/ghost.h"\n')
    caught("src detour spelling", "src/api/room_param.c",
           '#include "room_param.h"\n'
           '#include "../../src/api/form.h"\n')
    caught("src same-layer by path", "src/api/room_param.c",
           '#include "room_param.h"\n#include "../api/form.h"\n')
    caught("src missing sibling", "src/api/room_param.c",
           '#include "room_param.h"\n#include "ghost.h"\n')
    # Floors catch a collapsed parse.
    fails, _ = check(good, existing, min_includers=99)
    if not any("floor" in f for f in fails):
        bad.append("includer floor not enforced")
    fails, _ = check(good, existing, min_includes=999)
    if not any("floor" in f for f in fails):
        bad.append("include floor not enforced")
    fails, _ = check(good, existing, min_cross=99)
    if not any("floor" in f for f in fails):
        bad.append("cross floor not enforced")
    return bad


def main():
    fails = ["negative control: " + b
             for b in negative_controls()]
    includers = {}
    for path in sorted(ROOT.glob("src/**/*.c")):
        includers[path.relative_to(ROOT).as_posix()] = \
            path.read_text(errors="ignore")
    for name in sorted(ENTRIES):
        includers[name] = (ROOT / name).read_text(errors="ignore")
    existing = {p.relative_to(ROOT).as_posix()
                for base in ("src", "include")
                for p in (ROOT / base).rglob("*") if p.is_file()}
    found, (n_inc, n_total, n_cross) = check(
        includers, existing, MIN_INCLUDERS, MIN_INCLUDES,
        MIN_CROSS)
    fails += found
    if fails:
        print("arch12-layer-direction FAIL")
        for fail in fails:
            print(" -", fail)
        return 1
    print(f"arch12-layer-direction-ok ({n_inc} includers, "
          f"{n_total} quoted includes, {n_cross} cross/public "
          "arrows, direction pinned)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
