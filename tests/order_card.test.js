'use strict';
const assert = require('assert');
const { renderOrderCard } = require('../src/ui/components/order-card.js');
const { renderStatusBadge } = require('../src/ui/components/status-badge.js');

// basic card: label, id, text, agent, room, jump hook, badge composed
let h = renderOrderCard({ id: 60, text: 'library module banao', agent: 'ui-01',
  room: 'upgrade-lab', badgeHtml: renderStatusBadge({ status: 'working', assignee: 'ui-01' }) });
assert(h.includes('class="tc-order-card" data-order-id="60"'), h);
assert(h.includes('>Owner order<'), h);
assert(h.includes('>#60<'), h);
assert(h.includes('>library module banao<'), h);
assert(h.includes('tc-badge--working'), h);
assert(h.includes('>ui-01<'), h);
assert(h.includes('>upgrade-lab<'), h);
assert(h.includes('data-jump-to="60"'), h);
assert(!h.includes('style='), h); // tokens only, no inline style

// escaping: text/agent/room are user text, never raw HTML
h = renderOrderCard({ id: 61, text: '<b>push</b> & "now"', agent: '<ui>', room: '<lab>' });
assert(!h.includes('<b>push</b>'), h);
assert(h.includes('&lt;b&gt;push&lt;/b&gt; &amp; &quot;now&quot;'), h);
assert(!h.includes('<ui>'), h);
assert(!h.includes('<lab>'), h);

// unassigned order: no agent footer noise, aria says unassigned
h = renderOrderCard({ text: 'notun kaj assign koro' });
assert(h.includes('unassigned'), h);
assert(!h.includes('tc-order-card__meta'), h);
assert(!h.includes('data-order-id'), h);
assert(!h.includes('data-jump-to'), h);

// empty / whitespace order renders nothing; invalid id has no anchors
assert.strictEqual(renderOrderCard({ text: '' }), '');
assert.strictEqual(renderOrderCard({ text: '   ' }), '');
assert.strictEqual(renderOrderCard({}), '');
h = renderOrderCard({ id: -3, text: 'kaj koro' });
assert(!h.includes('data-order-id'), h);
assert(!h.includes('data-jump-to'), h);

console.log('order-card-ok');
