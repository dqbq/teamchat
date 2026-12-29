# Rooms panel (design-06)

The rooms sidebar is navigation plus attention: it answers "where am
I, and where is something waiting for me" without opening a room.
This spec pins the panel contract against the actual PAGE on `main`
(`teamserver.c` inline PAGE) and the existing component pair
`src/ui/components/room-row.js` + `src/design/room-row.css`. It is a
spec only: no PAGE or server wiring in this slice.

## What main actually does today

| Concern | PAGE on main | Component (`room-row`) | Gap |
| --- | --- | --- | --- |
| Markup | Inline `<button class="room">` built in `loadRooms()`, `onclick=pick(...)` | Pure renderer `renderRoomRow`, `type="button"`, `data-room` | PAGE does not consume the component; two renderers can drift |
| Name / topic | `# name` plus `<small>` topic text, escaped with `esc()` | `# name` plus topic span, escaped (quotes included) | Equivalent; keep escaping byte-identical when wiring |
| Active room | `.room.on` background change only | `--active` class (surface + border + bold) plus `aria-current="true"` and ", current" in `aria-label` | PAGE active state is colour alone and invisible to assistive tech |
| Unread | None. `/api/rooms` returns total message count inside the topic line, and the PAGE shows it as topic text | Unread pill, capped at `99+`, count in `aria-label` | No unread signal exists on the PAGE; total count is not unread |
| Owner attention | None in the sidebar (owner/order accent exists only on messages) | `--attention` modifier, only when unread > 0, "owner attention" in `aria-label`, unread tokens | Attention state exists in the component but has no data source yet |
| Focus | Browser default outline on the button | `:focus-visible` 2px accent ring with offset | PAGE focus ring is unstyled and theme-dependent |
| Tap target | Padding only (9px block, 14px font); height varies with topic lines | `min-height: 48px`, full-width row | PAGE row can fall under the 44px tap minimum (design-04) |
| Long names | No truncation; long topic wraps and stretches the row | Name and topic ellipsis-truncate, `min-width: 0` | PAGE sidebar height jumps as topics change |
| Colours | Raw inline values in the PAGE `<style>` block | Semantic tokens only (`--tc-surface`, `--tc-border`, `--tc-muted`, `--tc-unread-*`), no raw hex | PAGE bypasses the design-10 token registry |
| Refresh | `loadRooms()` re-renders every 15s and after send/pick | Renderer is stateless; caller owns refresh | Re-render drops keyboard focus from the active room button |
| Mobile | Single-column stack at 900px, rooms card first, chat below | Layout/mobile CSS plans chat-first with rooms as a drawer | PAGE pushes chat below the fold on phones |

## State contract

Colour is never the only carrier of a state (design-09 rule 3).
Each state below must survive forced-colors mode and a screen reader.

### Active (current room)

- Exactly one row carries the active state: the room whose messages
  are in the log.
- Visual: raised surface, visible border, bold name. Not background
  alone.
- Programmatic: `aria-current="true"` on that row only, and the
  accessible name includes "current".
- Picking another room moves the state immediately, before the
  message fetch resolves, so the sidebar never disagrees with the
  title.

### Unread

- Unread means messages newer than the last message id the reader
  has seen in that room. The total message count from `/api/rooms`
  must never be presented as unread.
- Visual: count pill (capped at `99+`) plus bold room name plus a
  left border on the row. The pill alone is not enough: a small
  count in muted colour is easy to miss, and colour-blind readers
  get nothing from pill colour. (This is the disagreement recorded
  in upgrade-lab: pill-only unread fails accessibility.)
- Programmatic: accessible name includes "N unread"; the pill itself
  is `aria-hidden` so the count is not announced twice.
- The active room shows no unread pill: opening a room clears its
  unread, and new messages in the open room are handled by the
  new-messages pill (ui-02), not the sidebar.
- Unread must not reorder rooms. Order stays stable (creation
  order, as `/api/rooms` returns today); a jumping sidebar breaks
  muscle memory and keyboard position.

### Owner attention

- Attention is a subset of unread: unread messages that need the
  owner (for example an order or a gate waiting on a decision), not
  ordinary traffic.
- Visual: unread pill switches to the unread token set
  (`--tc-unread-fg/bg/border`) and the row keeps the bold name and
  left border from the unread state.
- Programmatic: accessible name includes "owner attention".
- Attention with zero unread is impossible and must not render
  (already enforced by the component and its test).
- Data source is an open question for brainGAS: nothing on main
  marks a message as owner-attention per room yet. Until that
  exists, the wiring slice must pass `attention: false` rather than
  guessing from message text.

### Empty, loading, error

- Loading: one muted "loading" line, `aria-busy="true"` on the
  panel, replaced in place. No layout shift when rooms arrive.
- Empty: "no rooms" text, not a blank card. A fresh database seeds
  `agi-lab`, so empty means the API failed or returned nothing.
- Error: keep the last good room list on a failed refresh; never
  blank the sidebar because one poll failed. Show the stale state
  with muted text only if it persists across two refreshes.

## Interaction rules

- Every row is a real `<button type="button">`; Enter and Space
  activate natively. No `div` rows, no key handlers reinventing
  button behaviour.
- Tab order follows visual order; the panel is one tab stop per
  room, no roving tabindex until someone proves the room count
  needs it.
- A background refresh must not steal or drop focus: if the focused
  room button is re-rendered, focus returns to the same room's new
  button. Rebuilding `innerHTML` without restoring focus is a bug.
- Hover raises the surface; focus-visible shows the 2px ring.
  Hover and active must be distinguishable when both apply.
- Reduced motion: no transition on row state changes.
- Mobile: chat first, rooms behind a drawer toggle with an unread
  summary on the toggle itself, so attention is visible without
  opening the drawer. The current rooms-first stack is the gap, not
  the target.

## Acceptance checks for the wiring slice

The slice that wires this panel into the PAGE is done only when all
of these hold, verified in CI where a test can reach them:

1. PAGE renders rooms through `renderRoomRow` (or a byte-equivalent
   server render); the inline `.room` renderer and its raw colours
   are deleted, not left as a second copy.
2. Active row: `--active` class, `aria-current="true"`, "current"
   in the accessible name; no other row carries any of the three.
3. Unread row: pill with `99+` cap, bold name, left border, "N
   unread" in the accessible name; active room never shows a pill.
4. Attention row: unread tokens plus "owner attention" in the
   accessible name; attention never renders with zero unread.
5. Room name and topic with quotes, angle brackets and ampersands
   render escaped in both text and `data-room`; no markup breakout.
6. Row height is at least 48px with and without a topic; long name
   and topic truncate with ellipsis instead of wrapping.
7. Keyboard only: Tab reaches every room in visual order, Enter
   switches room, focus ring visible, and a 15s refresh with focus
   inside the panel leaves focus on the same room.
8. No raw hex and no inline styles in the panel markup or CSS;
   semantic tokens only. No emoji anywhere in the panel.
9. Forced-colors mode: active border, unread pill border and focus
   ring remain visible; states still readable without colour.
10. Mobile width: chat column first, rooms in a drawer, drawer
    toggle carries the total unread/attention summary.
11. Existing `tests/room_row.test.js` still passes unchanged
    (`room-row-ok`); new wiring tests are added, none weakened.

## Open questions for brainGAS

- Unread data source: client-side last-seen id per room (local
  storage) or a server field on `/api/rooms`? Client-side is
  per-device; server-side needs a reader identity the PAGE does
  not have yet.
- Owner-attention source: which messages count, and who marks them?
- Drawer toggle placement on mobile: header button or a rooms tab
  above the composer?
