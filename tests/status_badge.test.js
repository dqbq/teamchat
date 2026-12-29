'use strict';
const assert = require('assert');
const { normalizeOrderStatus, renderStatusBadge } = require('../src/ui/components/status-badge.js');
assert.strictEqual(normalizeOrderStatus('assigned'), 'received');
assert.strictEqual(normalizeOrderStatus('in_progress'), 'working');
assert.strictEqual(normalizeOrderStatus('completed'), 'done');
assert.strictEqual(normalizeOrderStatus('bogus'), null);
assert.strictEqual(renderStatusBadge({ status: 'bogus' }), '');
const html = renderStatusBadge({ status: 'working', assignee: '<ui-01>' });
assert(html.includes('tc-badge--working'), html);
assert(html.includes('Working - &lt;ui-01&gt;'), html);
assert(!html.includes('<ui-01>'), html);
assert(html.includes('aria-label="Order status: Working, assigned to &lt;ui-01&gt;"'), html);
assert(renderStatusBadge({ status: 'done' }).includes('>Done<'));
// design-02 spec #68/#71 coverage: mapping variants, all 3 states
for (const [raw, want] of [['pending','received'],['order','received'],['active','working'],
  ['complete','done'],['',null],[null,null]]) {
  assert.strictEqual(normalizeOrderStatus(raw), want, String(raw));
}
for (const [status, label] of [['received','Order received'],['working','Working'],['done','Done']]) {
  const h = renderStatusBadge({ status });
  assert(h.includes('tc-badge--' + status), h);
  assert(h.includes('>' + label + '<'), h);
  assert(h.includes('aria-hidden="true"'), h);   // shape decorative, label carries meaning
  assert(!h.includes('style='), h);              // tokens only, no inline style
  assert(!h.includes('tabindex'), h);            // non-interactive span
}
assert(renderStatusBadge({ status: 'assigned' }).includes('Order received'));
console.log('status-badge-ok');
