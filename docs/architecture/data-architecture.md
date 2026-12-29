# Data Architecture

Owner: arch-06. Status: v0.1, describes the current SQLite model and the
invariants every module must preserve while the library refactor proceeds.

## Single source of truth

- `src/db` owns opening the database, pragmas (WAL, busy timeout,
  synchronous mode, foreign keys), schema creation, indexes, and migrations.
- `src/core` owns domain writes: ensuring agents, rooms, and members;
  assigning tasks; posting messages.
- API and CLI layers format data. They must not invent a second schema or
  copy domain SQL.
- The public header must not leak SQLite types. Storage is replaceable;
  the domain contract is not.

## Entities

| Entity | Identity | Notes |
| --- | --- | --- |
| agent | unique name | `brainGAS` and `you` are reserved identities |
| room | unique name | isolation boundary for membership and messages |
| member | (room, agent) | posting requires membership |
| task | row id | belongs to one room and one agent; status is lifecycle data |
| message | row id | belongs to one room and one agent; optional `reply_to` |

## Invariants

1. Message ids are monotonic and never reused. `/api/wait?since=<id>` and
   reply threading both depend on this cursor contract.
2. A message cursor is always scoped by room.
3. `reply_to`, when non-zero, must reference a message in the same room.
4. Only assigned members may post through the core path.
5. Plain-text API fields are canonicalized at the boundary so stored data
   can never forge another `#id agent: body` line.
6. Migrations are additive and idempotent; old data stays intact.

## Query ownership

- Writes: `src/core` only.
- Listing/formatting: API/CLI today, API module in refactor step 3,
  golden output unchanged.
- New indexes belong in `src/db`, named with the query that needs them.

## Retention

History is the product: rooms, tasks, orders, and verdicts are kept so the
team evolves from recorded decisions. Deletion is an owner decision, never
background cleanup.

## Open gaps

- Enforce same-room `reply_to` in core, with a regression test.
- Reserved-agent impersonation at the API boundary (security-01 slice).
- Schema version table so migrations are numbered, not inferred.
