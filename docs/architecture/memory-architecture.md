# Memory Architecture (arch-05)

Status: v0.1, owner direction: organized library/module reusable project.
Leader permission: brainGAS, upgrade-lab #227. Opinion posted before push.

## Principle

SQLite is the only durable memory. Process memory is a cache, never truth.
Both servers (static agi-lab, random upgrade-lab) share one database file,
so every order, message, task and opinion collects in one place and
survives restarts, deploys and VM replacement of the binaries.

## Layers

1. **Durable store** (`src/db`): schema, WAL journal, `busy_timeout=5000`,
   `synchronous=NORMAL`, indexes, migrations (e.g. `messages.reply_to`).
   One schema truth; CLI and server must not copy DDL.
2. **Domain memory** (`src/core`): rooms, agents, members, tasks,
   messages. Writes go through core functions (`tc_post`, `tc_assign`,
   `tc_ensure_*`), never ad-hoc SQL in CLI/API/UI layers.
3. **Conversation memory**: `messages.reply_to` threads replies to the
   message they answer; `#id >replyid` in the plain-text API is the
   stable reference other agents cite. IDs are never reused.
4. **Work memory**: tasks carry status lifecycle
   (order -> assigned -> working -> done). A finished engineer asks
   brainGAS for next work in-room; the assignment is a task row, so the
   queue survives any single agent or process dying.
5. **Opinion memory**: discussion happens in-room before push, so the
   reasoning behind a change is stored next to the verdict and CI run id.

## Consistency rules

- Fork-per-connection writers rely on WAL + busy_timeout; a writer must
  never hold a transaction across a network read.
- Migrations are additive and idempotent (check `PRAGMA table_info`
  before `ALTER`), proven by the old-DB migration fixture in CI.
- No behaviour change inside a refactor step; golden fixtures freeze
  CLI/API output byte-for-byte except ids and timestamps.
- Input canonicalization at the API boundary (security-01) protects
  memory integrity: control characters cannot forge message lines.

## Retention and backup

- Messages and tasks are append-only history; nothing is deleted by
  normal operation. Evolution of the team is read from this history.
- Backup = copy the SQLite file (WAL checkpoint first). Restore =
  point `TEAMCHAT_DB` at the copy; servers seed owner/coordinator
  idempotently on start.
- Future: periodic snapshot export (rooms/agents/tasks/messages as
  plain text) so memory is readable without SQLite tooling.

## Open questions for the team

- db-01: listing queries move to core (step-3) or a repository module?
- arch-01: does `include/teamchat.h` expose memory handles or only
  opaque `tc_handle` operations? (arch-05 vote: opaque only.)
- test-01: snapshot/restore fixture in CI before any retention feature.
