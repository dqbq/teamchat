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

## Migration order

step-0 golden (done) -> step-1 db (done) -> step-2 core writes (done)
-> step-3 api + listing queries -> step-4 ui/design from PAGE -> thin
entry points over public header.
