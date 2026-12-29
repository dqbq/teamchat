'use strict';
const assert = require('assert');
const { nextSince, planAppend, mergeAppend } =
  require('../src/ui/components/message-list.js');

const existing = [
  { id: 1, agent: 'api-01', body: 'a' },
  { id: 2, agent: 'ui-02', body: 'b' },
  { id: 5, agent: 'api-02', body: 'c' }
];

// Cursor: highest id, empty/garbage lists are 0.
assert.strictEqual(nextSince(existing), 5);
assert.strictEqual(nextSince([]), 0);
assert.strictEqual(nextSince(null), 0);
assert.strictEqual(nextSince([{ id: 'x' }, null, { id: 3 }]), 3);

// Dedupe by id: overlap with existing + repeats inside the batch,
// first occurrence wins; invalid ids dropped, never appended.
let plan = planAppend({
  existing,
  incoming: [
    { id: 5, agent: 'api-02', body: 'overlap refetch' },
    { id: 7, agent: 'api-01', body: 'new' },
    { id: 7, agent: 'api-01', body: 'repeat in batch' },
    { id: 0, agent: 'x', body: 'bad' },
    { id: 'nope', agent: 'x', body: 'bad' },
    null
  ],
  scrollTop: 900, clientHeight: 100, scrollHeight: 1000
});
assert.deepStrictEqual(plan.append.map((m) => m.id), [7]);
assert.strictEqual(plan.append[0].body, 'new');
assert.strictEqual(plan.appendedCount, 1);
assert.strictEqual(plan.duplicateCount, 2);
assert.strictEqual(plan.invalidCount, 3);
assert.strictEqual(plan.nextSince, 7);
// Scroll decision reused from new-messages-pill: near bottom.
assert.strictEqual(plan.scrollDecision, 'autoscroll');

// Append-only + sorted append: existing order untouched even when
// incoming arrives shuffled or contains older unseen ids.
const merged = mergeAppend(existing, [
  { id: 9, agent: 'a', body: 'i' },
  { id: 6, agent: 'a', body: 'f' },
  { id: 3, agent: 'a', body: 'older unseen' }
], { scrollTop: 0, clientHeight: 100, scrollHeight: 1000 });
assert.deepStrictEqual(
  merged.messages.map((m) => m.id), [1, 2, 5, 3, 6, 9]);
assert.deepStrictEqual(merged.append.map((m) => m.id), [3, 6, 9]);
assert.strictEqual(merged.nextSince, 9);
// Scrolled up with new messages -> pill, not a forced jump.
assert.strictEqual(merged.scrollDecision, 'pill');

// Inputs never mutated.
assert.deepStrictEqual(existing.map((m) => m.id), [1, 2, 5]);
assert.strictEqual(existing.length, 3);

// No new messages -> scroll 'none', cursor unchanged.
plan = planAppend({ existing, incoming: [{ id: 2, agent: 'ui-02' }] });
assert.strictEqual(plan.appendedCount, 0);
assert.strictEqual(plan.scrollDecision, 'none');
assert.strictEqual(plan.nextSince, 5);

// Own message autoscrolls even when scrolled up (pill rule reuse).
plan = planAppend({
  existing,
  incoming: [{ id: 8, agent: 'ui-02', body: 'mine' }],
  ownAgent: 'ui-02',
  scrollTop: 0, clientHeight: 100, scrollHeight: 1000
});
assert.strictEqual(plan.scrollDecision, 'autoscroll');

// Injected decideScroll wins (PAGE can pass its bundled copy).
let injectedArgs = null;
plan = planAppend({
  existing,
  incoming: [{ id: 8, agent: 'api-01', body: 'x' }],
  decideScroll: (args) => { injectedArgs = args; return 'pill'; }
});
assert.strictEqual(plan.scrollDecision, 'pill');
assert.strictEqual(injectedArgs.newCount, 1);
assert.strictEqual(injectedArgs.ownMessage, false);

// Garbage in, safe plan out.
plan = planAppend(null);
assert.deepStrictEqual(plan.append, []);
assert.strictEqual(plan.nextSince, 0);
assert.strictEqual(plan.scrollDecision, 'none');

console.log('message-list-ok');
