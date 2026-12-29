# Agents panel — design-07 contract vs actual PAGE

Owner: design-07 (agents panel UX). Opinion: upgrade-lab #438, #480.
Components: `src/ui/components/agent-row.js`, `status-badge.js`,
`task-row.js`. Tokens: design-10 registry only, no raw hex, no emoji.

## Actual PAGE today (teamserver.c)

- Right card: `Agents` list, then `Tasks / Orders` below it.
- `loadAgents()` renders each `/api/agents` line as one escaped
  `.item` div — flat list, no team grouping, no status, no search.
- `loadTasks()` parses `name [status] task` inline and renders a
  `.st` span — a second, divergent status renderer.
- `/api/agents` returns `name, role` only: no status, no last-active.
  So the PAGE cannot show Working/Waiting/Asking yet; that is a data
  gap, not a styling gap. Do not fake status client-side.

## Parity gaps

| Contract | PAGE today | Gap |
|---|---|---|
| Team-grouped sections with counts | Flat 70+ list | Owner cannot see who works |
| Status shape + label per agent | No status at all | Data source missing |
| Sort Working, Asking, Waiting | DB id order | Working buried |
| Search + only-working filter | None | 70+ rows unscannable |
| agent-row pure renderer | Inline `.item` string | Two truths drift |
| Badge only for agent status | `.st` span on tasks | Rows look identical |
| Panel scrolls, page does not | Whole card grows | Chat column pushed |
| 44px tap, focus-visible | Plain divs | Not interactive/a11y |

## Contract

1. **Badge rule (design-07 vs design-08):** status-badge is only for
   agent status (Working / Waiting / Asking brainGAS). Task rows show
   status as text + aria-label, never a badge — otherwise agent rows
   and task rows read as the same thing in one panel.
2. **Hierarchy:** panel header (Agents + working count), filter row
   (search input + only-working toggle, 44px), team sections
   (theorem/lean/audit/c-eng/data/arch/design/ui/api/db/security/test)
   with sticky group header + count, agent-row inside, then
   Tasks / Orders section below — never interleaved.
3. **Row:** status shape + label (colour never alone), name semibold,
   role one line ellipsis, last-active right. aria-label:
   `name, role, Working, last active 2m ago`.
4. **Sort:** Working first, then Asking, then Waiting; recent first
   inside a group. Empty team section hides.
5. **States:** loading skeleton rows (not `loading…` text swap),
   empty `no agents yet`, error keeps last good list + retry note,
   overflow: panel-internal scroll, long role/name ellipsis,
   refresh must not reset scroll or steal focus from search.
6. **Mobile:** panel moves into drawer under tasks (design-04),
   same contract, no second renderer.

## Data needed before wiring

- `/api/agents` must add status + last-active (derived from latest
  message/task per agent, server-side truth). Until then agent-row
  stays unwired; wiring it to guessed status would lie to the owner.
- Status mapping stays in an adapter (design-02), component stays
  pure: no fetch, no polling, escaped output only.

## Acceptance checks for the wiring slice

1. 70+ agents: panel scrolls internally, chat column unchanged.
2. Working agents visible without scrolling past Waiting ones.
3. Search filters by name/role; only-working toggle composes.
4. Badge appears on agent rows only; task rows have none.
5. Status readable without colour (shape + label + aria).
6. Refresh keeps scroll position and search focus/value.
7. Long name/role ellipsizes, row height stays token height.
8. Empty, loading, and error states match contract above.
9. No raw hex, no emoji, tokens from design-10 registry only.
10. Golden fixtures updated in the same commit; CI green exact commit.
