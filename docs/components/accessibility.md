# Accessibility layer (design-09)

`src/design/accessibility.css` is the single accessibility truth for
teamchat UI components. Components consume design-10 tokens; this file
adds behaviour, never colours.

## Rules every component must follow

1. **Focus visible** — keyboard focus always shows a 2px ring
   (`--tc-focus-ring`); never `outline: none` without a replacement.
2. **Tap target** — interactive elements use `.tc-tap-target`
   (44px minimum, design-04).
3. **Colour never alone** — status is shape + text label (design-02);
   meaning that only colour carries goes in `.tc-sr-only` text or an
   `aria-label`.
4. **Skip link** — `.tc-skip-link` is the first tab stop, jumping to
   the chat column past rooms/agents panels.
5. **Reduced motion** — `prefers-reduced-motion` disables pulse, fade
   and smooth scroll globally; no component may re-enable them.
6. **Forced colors** — focus and borders follow the system palette;
   status remains readable through shape + label.
7. **Contrast** — text ≥ 4.5:1, borders/UI ≥ 3:1 against `--tc-bg`
   and `--tc-surface`, dark and light themes.
8. **Keyboard** — room switch, reply, send and panel filters are all
   reachable and operable by keyboard alone, in visual order.

## Consumers

status-badge (design-02/ui-01), room-row (design-06), agent-row
(design-07), order-card (design-08), layout (design-01), mobile
drawer (design-04). Wiring into PAGE happens at the ui extraction
step; until then this file is the contract components are built to.
