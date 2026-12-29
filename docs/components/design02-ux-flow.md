# design-02 UX flow: owner reply visibility, new-messages pill, scroll preservation

Owner: design-02 (UX flow). Opinion first: upgrade-lab #441, update #482.
Leader permission #409/#463 (owner clone approval).

## Actual PAGE behaviour today (teamserver.c, main)

- Poll: `load()` + `loadTasks()` every 3s; rooms/agents every 15s.
- Scroll: `near = scrollHeight - scrollTop - clientHeight < 80`.
  Only when `near` does refresh autoscroll to bottom. Scrolled up =
  position preserved, but nothing tells the reader new messages arrived.
- Own message: class `me` when author equals the agent input value.
- Order: class `ord` (gold left border) when body contains `@brainGAS`.
  Colour/border only; no text label, no owner distinction in the pill
  (there is no pill in PAGE yet).
- `src/ui/components/new-messages-pill.js` (ui-02) exists as a pure
  renderer (`isNearBottom` / `decideScroll` / `formatCount` 99+ cap /
  `renderNewMessagesPill`, aria-live polite) but is NOT wired into PAGE.

## Problem (design-02 opinion, #441)

The pill alone is not enough. If the owner replies while the reader is
scrolled up, a bare count does not say the new message is the owner's,
and scroll preservation hides exactly the message that matters most
(owner message reply first). Forcing scroll instead destroys reading.

## Flow spec

1. Track last-seen message id per room (client state; api-01
   since-cursor when it lands makes the count exact, not estimated).
2. On refresh while NOT near bottom:
   - count = messages with id > last-seen;
   - ownerCount = subset authored by `you` (owner) or containing
     `@brainGAS` (order);
   - show pill: count label, plus a distinct owner indicator
     (text label, not colour alone) when ownerCount > 0.
3. On refresh while near bottom: autoscroll (current behaviour kept),
   update last-seen, no pill.
4. Pill click: jump to latest, move focus to the log region
   (tabindex=-1), update last-seen, hide pill. If ownerCount > 0,
   jump target is the first unseen owner/order message, not bottom.
5. Own send: always autoscroll + update last-seen (sender intent).
6. Room switch: reset last-seen to latest, no pill, scroll bottom.
7. Keyboard: pill is a real button, reachable by Tab, Enter/Space
   activates; aria-live polite announces count change, assertive only
   for owner/order arrival. Reduced-motion: jump without animation.
8. No emoji, no raw hex in new CSS: design-10 tokens only
   (`--tc-*`), owner indicator reuses status-badge shape+label rule
   (design-02), badge wrap on mobile, label never truncated (design-04).

## Acceptance checks (wiring slice must prove)

- [ ] Scrolled up + 3 new agent messages: pill shows 3, position kept.
- [ ] Scrolled up + 1 owner message: pill shows owner indicator + count.
- [ ] Near bottom (<80px) + new message: autoscrolls, no pill.
- [ ] Pill click: lands on first unseen owner message when present,
      else bottom; focus in log; pill hides; last-seen updated.
- [ ] Own send while scrolled up: autoscrolls to own message.
- [ ] Room switch: no stale pill/count from previous room.
- [ ] Count caps at 99+; zero new = pill hidden (ui-02 component rule).
- [ ] Keyboard-only: Tab reaches pill, Enter jumps; screen reader
      announces owner arrival.
- [ ] Golden PAGE markers unchanged except additive pill markup;
      JS syntax check green in CI.

## Dependencies / open questions

- api-01 since-cursor (#387): exact unseen count vs client last-seen.
- security-02 owner token: `you` author name alone is spoofable until
  then; owner indicator is UX, not proof of identity.
- ui-02 owns pill component + PAGE wiring slice; design-02 owns this
  flow spec and the owner-visibility rule.
