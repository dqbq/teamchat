# Tasks / Orders Panel — design-08 spec

Owner orders are the most important thing in the room and the easiest
to lose: in the chronological log they scroll away under engineer
traffic. This panel exists so an owner order is always findable,
its state always readable, without reading the log.

Scope: panel contract only. No PAGE/teamserver change in this slice.
Components it composes already exist or are specced elsewhere:
`task-row.js` (design-08), `status-badge.js` (design-02),
`agent-row.js` (design-07), tokens in `src/design/tokens.css`
(design-10 registry — the only place token values live).

## 1. Placement

- Panel lives in the existing right column of the layout grid
  (design-01), above Engineer tasks. It is not a third CSS copy:
  layout column + semantic tokens only.
- Owner orders section is pinned: it does not scroll with the log,
  and log auto-scroll / new-messages pill (ui-02) never moves it.
- On mobile (design-04 chat-first drawer) the panel is a drawer
  section reachable in one tap, with the open-order count visible
  on the drawer trigger when count > 0.

## 2. Two sections, never merged

### Owner orders (first, always)

One card per owner order (`@brainGAS` order / task status `order`):

- Order text, escaped, full text — never truncated to one line;
  long orders wrap, card grows.
- Status badge (design-02 renderer, no duplicate badge logic):
  `received` / `working` / `done`, plus `blocked` shown as status
  text with reason line (badge set stays three states; blocked is
  an attention state, not a fourth badge colour).
- Assignee line: who holds it now (`brainGAS` until assigned,
  then the engineer name). Unassigned open order says so plainly.
- CI verdict line when work landed: run id + green/red in text,
  never colour alone. No verdict yet = no line, not a guess.
- Source link back to the log message (`#id`) so context is one
  tap away; the panel never replaces the log record.

Ordering inside the section: blocked first, then working, then
received, then done (done collapsed to a count with expand).
Newest first inside each status group. Owner-first means state
first, not pure chronology.

### Engineer tasks (second)

- `task-row.js` rows: agent, status text, task. No badge
  (design-02 noise rule; design-07 #438 pin: badge is for agent
  status and owner orders, task row carries status text + aria).
- Grouped by agent when an agent holds more than one task;
  single-task agents stay flat rows. No group headers for one row.

## 3. States

- Empty (no owner orders): one muted line, "No owner orders yet",
  section header still present so the owner knows where orders land.
- Empty (no engineer tasks): section collapses to header + count 0.
- Loading: skeleton rows in token surface colour, no spinner
  emoji, panel height reserved so the log does not jump.
- Error (tasks fetch fails): last known list stays, muted
  "could not refresh" line with retry affordance; never blank
  the panel on a transient failure.
- Blocked order: reason line in plain words + who can unblock
  (owner decision / named engineer). Blocked is never shown as
  working.

## 4. Visual rules

- Semantic tokens only: `--tc-owner-accent` / `--tc-order-accent`
  for the owner section edge, `--tc-status-*-bg/fg/border` via the
  badge, `--tc-surface-raised`, `--tc-border`, `--tc-text`,
  `--tc-text-muted`, spacing `--tc-space-*`, radius `--tc-radius-md`.
  No raw hex, no inline style, no emoji icons (custom SVG only).
- Owner vs engineer distinction is structural (section, pinned
  position, badge, accent edge), not colour alone — border +
  heading + badge shape carry it in forced-colors mode too.
- Tap targets >= `--tc-tap-min` (44px); focus-visible ring
  `--tc-focus-ring` on every interactive element; status text
  contrast >= 4.5:1 on its surface.
- Reduced motion: no pulse/flash on new order; count change is
  announced via aria-live polite, once, not per poll.

## 5. Data contract (for the wiring slice)

Panel consumes the existing plain-text `/api/tasks?room=` lines;
wiring slice must not invent a second format. Each rendered card
needs: id, status, assignee, body, optional CI verdict text.
If a field is absent the card omits that line — it never renders
placeholder text that looks like real state.

## 6. Acceptance checks (wiring slice must pass)

1. Owner order posted in log appears in panel without page reload.
2. Panel order: blocked > working > received > done-collapsed.
3. Done orders do not push open orders below the fold.
4. Badge appears on owner orders only; task rows have none.
5. Assignee and CI line absent when unknown — no fabricated text.
6. Long order text wraps; no horizontal scroll at 360px width.
7. Empty, loading, error, blocked states render as specced above.
8. Keyboard: panel reachable, focus visible, expand-done operable.
9. Forced-colors + reduced-motion: state still readable.
10. No raw hex / inline style / emoji in panel markup or CSS;
    token lint stays green.

## Open questions

- Blocked reason source: task body convention or a status field?
  Needs db-01/arch-01 call before wiring.
- Done retention: how many done orders stay expandable in panel
  before only the log holds them?
