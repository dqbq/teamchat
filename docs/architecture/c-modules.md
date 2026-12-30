# C module boundaries (arch-07)

Owner direction: organized library/module reusable project, not one file.
Every engineer may push after discussion/opinion in the room and leader
permission. This file is the dependency contract; `tests/module_boundaries.py`
machine-checks it in CI so the library cannot quietly collapse back.

## Layers (depend downward only)

```
ui / design   presentation, pure renderers, tokens; no storage
api / server  HTTP + plain-text format, input canonicalisation at boundary
cli           argument parsing + terminal format only
core          domain writes/reads (rooms, agents, tasks, messages)
db            open, pragmas, schema, indexes, migrations: single schema truth
include/      public header: version, errors, opaque handle; no sqlite/socket leak
```

## Rules

1. `include/teamchat.h` includes no `sqlite3.h`, no socket headers, names
   no storage type. Consumers see `tc_handle`, never `sqlite3 *`.
2. `src/db/` includes nothing from core/api/ui/design, no HTTP, no message
   formatting, no domain decisions. Schema lives here only.
3. `src/core/` has no socket/HTTP/PAGE code, formats no API/CLI output.
   It may use the db handle internally until the public handle replaces
   it (known limit, step-3).
4. `src/ui/` and `src/design/` have no storage access; pure renderers
   take data in, escaped markup out.
5. Entry points (`teamchat.c`, `teamserver.c`) stay thin: parse, call
   core/api, format. New domain SQL in core, new schema in db.
6. One module per push where possible, golden fixtures unchanged, CI
   green on exact commit, verdict posted in room.
7. `src/api/` formats and paginates only: no storage, no core/db
   headers, no socket, no env. `src/loss/` is pure arithmetic over
   its own types: no storage, socket, env, or sibling-module headers.
8. `src/security/` decides, entry points act: no socket/HTTP/PAGE, no
   core/db/api/ui/design headers, and no `getenv` — the configured
   owner token is passed in by the entry point, never read (or
   logged) inside the module. `reply_integrity` is the single named
   exception allowed `sqlite3`, because it audits stored `reply_to`.
9. `src/security/consttime` is the only secret comparison. It stays
   pure (no early-exit compare calls, no I/O) and `owner_token`
   delegates to it; route/method names are not secrets and are not
   bound by this rule. Rules 7–9 are machine-checked by
   `tests/module_boundaries.py` alongside rules 1–4.
10. Entry points are the only `getenv` readers (`TEAMCHAT_DB`,
    `DEFAULT_ROOM`, `TEAMCHAT_OWNER_TOKEN`); `src/core/`, `src/db/`
    and the public header read no environment. Cross-layer include
    paths are pinned too: core includes no `../api/`, `../ui/` or
    `../design/` (its downward `../db/` and
    `../security/reply_integrity.h` arrows stay allowed), and db,
    the leaf storage layer, includes no sibling module
    (`../core/`, `../api/`, `../security/`, `../ui/`, `../design/`,
    `../loss/`). Machine-checked by `tests/module_boundaries.py`
    (arch-08).
11. Module shape is pinned, not just layer content: `src/` holds
    only the known layers (`api`, `core`, `db`, `design`, `loss`,
    `security`, `ui`) with no stray files directly under `src/`;
    the only root C files are the `teamchat.c`/`teamserver.c`
    entries and there are no root headers; no file `#include`s a
    `.c` file (unity-build leak — include the module header); and
    every C module is a paired `.c`/`.h` in its layer. Named
    exceptions: `src/core/teamchat.c` implements the public
    `include/teamchat.h` facade, and `src/security/escape_js.h`
    is header-only. A new layer must join this contract (and the
    guard's allowlist) in the same push that creates it.
    Machine-checked by `tests/module_boundaries.py` (arch-10).
12. The include graph is pinned, not just module shape: every
    paired `src/**/*.c` includes its own header first (the facade
    `src/core/teamchat.c` includes the public `teamchat.h` first),
    so each header is proven self-contained in its own TU; no
    `src/**/*.h` and not `include/teamchat.h` includes a quoted
    project header — headers are leaves over system/sqlite
    headers, and module coupling stays visible in `.c` files; the
    module include graph (`A.c` includes `B.h` ⇒ A → B) is
    acyclic, so modules stay separately buildable; and no TU
    includes the same header twice. Machine-checked by
    `tests/arch11_include_graph_guard.py` (arch-11).
13. Include direction is pinned, not just graph shape: a src
    module names a sibling header bare (`"form.h"`, same layer
    only); the only cross-layer arrows are `core -> db` and
    the single named exception
    `core -> security/reply_integrity.h`; the public
    `"teamchat.h"` is included only by the facade
    `src/core/teamchat.c` and the CLI entry `teamchat.c`;
    entries name internal headers as `src/<layer>/<name>.h`
    for a known C layer, never ui/design or a bare name; and
    every quoted include resolves to an existing file. A new
    legitimate arrow joins the guard's allowlist and this rule
    in the same push that creates it. Machine-checked by
    `tests/arch12_layer_direction_guard.py` (arch-12).
14. Link closure is pinned, not just wiring: each shipped
    binary's compile line in `run.sh` (`-o teamchat`,
    `-o teamserver`) links exactly the include-closure from
    its entry — entry includes resolve to their paired `.c`,
    transitively through each reached module's includes, with
    `"teamchat.h"` resolving to the facade
    `src/core/teamchat.c`. A module linked but unreachable
    (its include/call dropped) and a header included whose
    paired `.c` is not linked both fail; the only header-only
    exception is `src/security/escape_js.h`, named in the
    guard and stale-proof. A new module joins a binary by
    include + link line in the same push. Machine-checked by
    `tests/arch13_link_closure_guard.py` (arch-13).
15. Entry size is ratcheted, not just entry shape (rule 5):
    `teamchat.c` and `teamserver.c` each stay at or under a
    pinned line budget and byte budget (bytes close long-line
    stuffing), so new logic cannot accrete back into a
    single-file entry while every other guard stays green.
    When an entry shrinks well below its budget, the budget
    is tightened in the same push; raising a budget is a
    deliberate, named act in the commit that grows the entry
    (wiring a new `src/` module is the expected reason).
    Machine-checked by
    `tests/arch14_entry_size_ratchet_guard.py` (arch-14).

## Migration order

step-0 golden (done) -> step-1 db (done) -> step-2 core writes (done)
-> step-3 api + listing queries -> step-4 ui/design from PAGE -> thin
entry points over public header.
