'use strict';
const assert = require('assert');
const { parseTaskLine, taskIdAttrs } = require('../src/ui/components/task-line.js');
const { renderOrderCard } = require('../src/ui/components/order-card.js');

// api-02 #568 contract line: id extracted, stripped from display text
let p = parseTaskLine('prover [assigned] [task#1] test task');
assert.deepStrictEqual(p, { agent: 'prover', status: 'assigned', taskId: 1, task: 'test task' });
assert.strictEqual(taskIdAttrs(p), ' data-task-id="1" data-order-id="1"');

// wiring: parsed id feeds order-card's existing data-order-id anchor
let h = renderOrderCard({ id: p.taskId, text: p.task, agent: p.agent });
assert(h.includes('data-order-id="1"'), h);
assert(h.includes('>test task<'), h);
assert(!h.includes('[task#'), h);

// task body starting with [task#9] is text, not the contract field
p = parseTaskLine('brainGAS [order] [task#42] [task#9] kaj');
assert.strictEqual(p.taskId, 42);
assert.strictEqual(p.task, '[task#9] kaj');

// legacy line without the field still parses, no anchor emitted
p = parseTaskLine('ui-01 [assigned] order-card banao');
assert.deepStrictEqual(p, { agent: 'ui-01', status: 'assigned', taskId: 0, task: 'order-card banao' });
assert.strictEqual(taskIdAttrs(p), '');

// invalid ids are never consumed as an anchor
for (const bad of ['ui-01 [assigned] [task#0] kaj', 'ui-01 [assigned] [task#-3] kaj',
                   'ui-01 [assigned] [task#x] kaj']) {
  p = parseTaskLine(bad);
  assert.strictEqual(p.taskId, 0, bad);
  assert.strictEqual(taskIdAttrs(p), '', bad);
}

// malformed / empty input parses to null, attrs stay safe on junk
assert.strictEqual(parseTaskLine(''), null);
assert.strictEqual(parseTaskLine(null), null);
assert.strictEqual(parseTaskLine('just some words'), null);
assert.strictEqual(taskIdAttrs(null), '');
assert.strictEqual(taskIdAttrs({ taskId: '1" onmouseover="x' }), '');
assert.strictEqual(taskIdAttrs({ taskId: 1.5 }), '');

// trailing newline from the plain-text API is tolerated
assert.strictEqual(parseTaskLine('prover [assigned] [task#7] kaj\n').taskId, 7);
console.log('task-line-ok');
