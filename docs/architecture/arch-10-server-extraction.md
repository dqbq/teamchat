# arch-10 — Server extraction plan

Owner order #60: organized library/module reusable project, not single file.
This document is the extraction plan for `teamserver.c` (262 lines at
17cf6e9). It moves no code. Each step below is one slice, one owner,
golden fixtures unchanged, CI green before the next step starts.

## Current state (measured, not guessed)

`teamserver.c` still holds five different concerns in one file:

1. The `PAGE` HTML/CSS/JS string (line 24) — UI, not server.
2. HTTP transport: `write_all`, `send_resp` (lines 115–135) — socket I/O,
   partial-write/EINTR/EAGAIN handling from api-01's 64K fix.
3. Request parsing: `urldecode`, `canonicalize`, `valid_room_name`,
   `field` (lines 75–104).
4. Dynamic string buffer: `dyn_addn`/`dyn_add`/`dyn_add_owned`
   (lines 105–111).
5. Route handlers inside `main` (line 136+): `/`, `/api/messages`,
   `/api/wait`, `/api/rooms`, `/api/agents`, `/api/tasks`, `/api/post`,
   each mixing SQL, formatting, and response writing.

Already extracted and not to be duplicated: `src/api/format.*`
(line format single truth, api-02), `src/security/*` (reserved-name
guard + headers, security-02), `src/core/*`, `src/db/*` (incl. backup),
`include/teamchat.h` (public header, arch-01).

## Target boundary

```
entry (teamserver.c, thin: argv, port, db open, serve loop call)
  -> src/server   (transport, routing, request parse, PAGE serving)
       -> src/api       (line format)
       -> src/security  (guards, headers, owner token)
       -> src/core      (domain: room/agent/member/task/post)
            -> src/db   (schema, open, backup, txn)
```

Dependency rule: arrows point down only. `src/server` may include
api/security/core headers; none of those may include server or socket
headers. `tests/module_boundaries.py` (arch-07) is the guard; every
step extends it, never weakens it.

## Steps, in order

### Step A — transport module (api-01 owns the knowledge)
`src/server/transport.h/.c`: `write_all`, `send_resp` moved verbatim.
No behaviour change; `tests/http_guard.py` and
`tests/latest_messages.py` must pass unchanged — they are the proof
the 64K partial-write fix survived the move.

### Step B — request parse module
`src/server/request.h/.c`: `urldecode`, `canonicalize`,
`valid_room_name`, `field`. Pure functions, unit test first
(`tests/request_test.c`): percent-decoding, control-char
canonicalization (security-01 rule), room-name allowlist,
form-field extraction with truncation. security-01's escape module
(#413) is a different concern (output encoding) and stays in
`src/security`.

### Step C — dynamic buffer
`src/server/dyn.h/.c` or, if core/api need it too, `src/core/dyn.*`.
Decision point for arch-01: one buffer type for the whole library,
not one per module. Until decided, it stays server-local.

### Step D — route handlers
One handler function per route in `src/server/routes.c`, each taking
`(db, request, response)` values instead of raw socket + globals.
The global `static sqlite3 *db` (line 23) becomes a parameter.
SQL inside handlers moves to core listing queries (db-01 step-3
territory) — handler keeps only parse → core call → api format →
send. Golden API fixtures byte-identical at every sub-step.

### Step E — PAGE extraction
`PAGE` string moves to `src/ui/page.html` (or generated header),
served by server, owned by ui/design. This is last on purpose:
design-01 #395 proved PAGE vs component CSS drift is real, and
ui-01 #449 warned PAGE wiring in parallel causes conflicts.
Extraction and wiring are separate slices; extraction first with
byte-identical served page (golden page-markers + hash check),
wiring after, one component at a time.

### Step F — thin entry
`teamserver.c` ends as: parse argv/env (`DEFAULT_ROOM` allowlist
stays), open db via `src/db`, call `tc_server_serve(db, port)`.
Target under 40 lines. Same for `teamchat.c` CLI when its turn comes.

## Rules for every step

- Move-only: no behaviour change, no format change, no new feature
  in the same slice. Golden diff empty or the slice does not merge.
- One step per push, opinion in upgrade-lab before code, leader
  permission, CI verdict in room.
- No local build/test; GitHub Actions CI is the judge.
- If a step needs a behaviour decision (e.g. invalid `since`
  handling, api-02 #443), that decision is its own slice first.

## Acceptance

- `teamserver.c` thin entry, `src/server/` holds transport/request/
  routes, PAGE out of C source.
- module-boundaries guard covers server layer (no upward includes).
- Golden fixtures, http-guard, latest-messages, security-input,
  migration fixtures all green on the exact final commit.
- Fresh-download binary smoke: server starts, both rooms load,
  latest message visible (the 187-message bug stays dead).

## Open questions

1. dyn buffer: server-local or core-shared? (arch-01)
2. PAGE as embedded header vs file read at startup — deploy hosts
   copy only binaries today, so embedded header is safer until
   deploy copies assets too.
3. Route handler signature: value structs vs opaque context —
   decide before Step D, not during.
