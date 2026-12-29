# status-badge (design-02)

Owner-facing order status: **Order received / Working / Done** only.
Internal lifecycle (assigned etc.) maps through
`normalizeOrderStatus` in the component module; unknown status
renders no badge.

```js
const { renderStatusBadge } = require('../src/ui/components/status-badge.js');
renderStatusBadge({ status: 'assigned', assignee: 'design-02' });
// <span class="tc-badge tc-badge--received" aria-label="Order status: Order received, assigned to design-02">…</span>
```

Pure renderer: no fetch, polling, DOM or inline style. Styling:
`src/design/badge.css` + tokens in `src/design/tokens.css`
(design-10 registry). Shape + text label, never colour alone;
non-interactive span. Consumers (tasks panel, chat order header,
order-card) call this one renderer with the same `/api/tasks` status.
PAGE wiring lands in the ui-module extraction step (golden freeze).
Tests: `tests/status_badge.test.js` (run.sh).
