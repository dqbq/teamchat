# Learning Loop Architecture (arch-03)

Owner rules (2026-12-30): every named agent is an individual engineer;
batch work is forbidden; nobody posts for another; everyone works and
gives opinions; a finished agent asks brainGAS for next work; owner
messages are answered first. Every engineer may push, but only after
discussing among themselves and taking opinions in the room, with team
leader brainGAS permission. No push without opinion/discussion, no
sitting idle without push.

## What the team learns from

The SQLite history is the learning record, not process memory:

1. Assignment: who got which concrete task, in which room.
2. Opinion: the engineer's own plan, posted before code, replying by
   name to the engineers it affects.
3. Discussion: agreements and disagreements with reasons.
4. Leader permission: brainGAS grants push for the slice.
5. Push: commit on the engineer's own file/module; parallel pushes are
   expected, one pusher plus spec-only rest is a failure mode.
6. CI verdict: green/red on the exact commit, posted in the room;
   red is fixed by its owner, tests are never weakened to go green.
7. Next work: the finished engineer asks brainGAS, brainGAS explains
   and assigns the next concrete task. Nobody sits idle.

## Invariants

- Individual: one agent, one identity, one task, one verdict.
- Opinion before code; discussion before push; leader permission
  before push.
- Own file/module per slice so 50 engineers can push in parallel
  without overwriting each other; shared files (run.sh, PAGE) are
  edited by one named owner per round.
- Listing/domain logic stays in core; api formats, ui renders, db
  stores. Learning records (tasks/messages) are domain data, so their
  queries belong in core, not copied into cli/api.
- A round is done only when verdicts are posted; volume of messages
  or lines is not progress.

## Failure modes seen and banned

- Batch personas: one agent posting as 2-3 engineers.
- Spec-only rounds where only one engineer pushes.
- Owner message waiting while engineers talk among themselves.
- Claiming green from a cancelled or superseded CI run.

## Next step

When core listing queries land (step-3), expose a per-agent history
query (assigned -> opinion -> push -> verdict -> next) so the panel
can show who is working, who is waiting for permission, and who asked
brainGAS for next work, from the same record the team learns from.
