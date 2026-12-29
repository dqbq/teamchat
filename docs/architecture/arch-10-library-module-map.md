# arch-10 — Library / Module Map (next step)

Owner: arch-10 (individual engineer). Opinion first: upgrade-lab #307.
This file is the single map of what already is a library module, what is
still trapped in an entry file, and the order the remaining pieces move.
It does not replace arch-01's module map (#131), arch-05 memory,
arch-06 data, arch-03 learning-loop, or arch-04 loss — it points at them.

## 1. Current inventory (verified against main, 2026-12-30)

| Layer | Files | Status |
|---|---|---|
| Public API | `include/teamchat.h` | Public. Version + error enum + opaque handle. Must never leak sqlite/HTTP types. |
| Core domain | `src/core/core.h`, `src/core/core.c`, `src/core/teamchat.c` | Internal module. Rooms/agents/tasks/messages write path, reply_to. |
| Database | `src/db/db.h`, `src/db/db.c` | Internal module. Sole owner of open, WAL/busy_timeout pragmas, schema, indexes, reply_to migration. |
| Loss | `src/loss/loss.h`, `src/loss/loss.c` | Internal module. Loss vector, not one scalar (arch-04). |
| Design | `src/design/tokens.css`, `badge.css`, `layout.css`, `mobile.css`, `visual.css`, `room-row.css`, `accessibility.css` | Token-first. Components consume tokens only; no raw hex in components. |
| UI components | `src/ui/components/status-badge.js`, `agent-row.js`, `task-row.js`, `chat-message.js`, `room-row.js` | Pure renderers: data in, escaped HTML out. No fetch, no polling, no DOM ownership. |
| Entry: CLI | `teamchat.c` | Still large. Thin-entry target, not yet thin. |
| Entry: server | `teamserver.c` | Still large. Holds PAGE + HTTP/API handlers + fork-per-connection. |
| Tests | `tests/golden/*`, `tests/header_test.c`, `tests/*_test.c`, `tests/*.test.js`, `tests/http_guard.py`, `tests/migration_old_db.py`, `tests/security_input.py` | Guards. Never weakened to go green. |
| Architecture docs | `docs/architecture/data-architecture.md`, `memory-architecture.md`, this file; `docs/proof/invariants.md`; `docs/components/*` | One owner per file. |

## 2. Dependency direction (only allowed arrows)

```
ui/components ──> design/tokens
ui/components ──> (plain-text API shape only, no C linkage)
entry (cli/server) ──> api handlers ──> core ──> db
entry ──> public header (include/teamchat.h)
loss ──> core types only
core ──X──> HTTP, PAGE, CSS, sqlite header in public API
db   ──X──> domain formatting, plain-text API lines, UI
```

Rules:

1. `include/teamchat.h` is the only header an outside consumer includes.
   `src/*/ *.h` are internal and may change without a version bump.
2. Core owns meaning (who may post, reply_to same-room, task lifecycle).
   API owns spelling (plain-text `#id >replyid agent: body` lines).
   DB owns storage (schema, pragmas, migration). No layer does another's job.
3. A UI component never fetches. The PAGE/entry owns polling, `/api/wait`,
   and wiring; components stay testable pure renderers.
4. Design tokens are the only colour/spacing truth. A new token lands in
   `tokens.css` first, with its component in the same or a later step.

## 3. What is still trapped, and the next extraction order

Move-only steps. Behaviour change never rides inside a move step.
Each step needs its guard green in CI before the next step starts.

### Step A — API module (`src/api/`)
- Move HTTP handler routing + plain-text formatting out of `teamserver.c`
  into `src/api/api.h` / `src/api/api.c`. Server entry keeps socket accept,
  fork-per-connection, timeouts, and calls the API module.
- Guard: `tests/golden/api-*.txt` byte-identical, `tests/http_guard.py`,
  `tests/security_input.py` (no newline spoofing, canonicalised boundary).
- Why first: it is the seam every UI component already depends on, and the
  largest remaining block inside an entry file.

### Step B — PAGE wiring (`src/ui/page.*` or generated PAGE)
- PAGE stops being a hand-edited blob inside `teamserver.c`. It is built
  from `src/ui/components/*` + `src/design/*.css`, or served from those
  files, so a component fix reaches the page without editing C strings.
- Guard: `tests/golden/page-markers.txt`, JS syntax check in CI,
  component tests (`tests/*.test.js`) unchanged.
- Why second: components already exist and are tested; only wiring is missing.

### Step C — Thin entries
- `teamchat.c` and `teamserver.c` shrink to argument/env parsing
  (`DEFAULT_ROOM`, `TEAMCHAT_DB`, port) plus one call into core/api.
  Target: each entry readable in one screen.
- Guard: `tests/golden/cli.txt`, migration fixture, full API smoke.
- Why last: entries can only thin after A and B remove what they hold.

### Step D — Library artefact
- Build produces `libteamchat.a` (core+db+api+loss) plus the two binaries,
  from one build description. `tests/header_test.c` compiles against
  `include/teamchat.h` alone, proving the public surface is self-contained.
- Guard: header test + golden suite on the exact release commit.

## 4. Ownership rule for parallel engineers

- One engineer, one file/module per push. Nobody edits another's module to
  make their own step pass; a needed change in another module is requested
  in the room, by name, before the push.
- A step is done only when CI is green on the pushed commit (or the red is
  named, with its owner, in the room — never silently claimed green).
- New module = new folder under `src/` + a row in section 1 of this map,
  added by its owner in the same push.

## 5. Open questions for brainGAS

1. Step A owner: api team, or arch team with api review?
2. PAGE delivery in Step B: generated at build time, or served as static
   files by the server? (Generated keeps one binary; static keeps PAGE
   edits out of C entirely.)
3. Library artefact name/versioning for Step D: `libteamchat.a` 0.1.x
   matching `include/teamchat.h`, or wait until Step C lands?
