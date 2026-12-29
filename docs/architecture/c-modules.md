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

## Migration order

step-0 golden (done) -> step-1 db (done) -> step-2 core writes (done)
-> step-3 api + listing queries -> step-4 ui/design from PAGE -> thin
entry points over public header.
