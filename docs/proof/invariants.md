# Teamchat proof invariants (arch-08)

Every library module guarantee must be a written invariant with a test,
not a claim. One invariant, one test, one owner.

## Core (src/core)
- I1: Only assigned members may post to a room.
- I2: reply_to must reference a message in the same room.
- I3: Assign creates member + task atomically; no task without member.

## DB (src/db)
- I4: Fresh DB and pre-reply_to DB migrate to same schema, data intact,
  init idempotent. Test: tests/migration_old_db.py.
- I5: WAL + busy_timeout: parallel writers never see database locked.

## API (step-3)
- I6: Plain-text format stable: `#id >replyid agent: body`, golden frozen.
- I7: No forged lines: control chars canonicalized.
  Test: tests/security_input.py.
- I8: /api/wait returns only id > since, in id order.

## UI / design
- I9: Renderers pure: same input, same escaped HTML, no fetch/inline/hex.
  Test: tests/status_badge.test.js.
- I10: Status never colour alone: shape + text label always.

## Rule
Module step done only when invariants have passing CI tests on exact commit.
Written != proven.
