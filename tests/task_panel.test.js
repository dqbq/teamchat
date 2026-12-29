'use strict';
/* task-panel planner guard (ui-02): /api/tasks lines partition into
   owner orders above engineer tasks via task-line parsing, sorted
   working-first then taskId, deduped by taskId, malformed counted.
   taskId is a tasks row id, never a jump-to-message hook. */
const assert = require('assert');
const { planTaskPanel, statusPriority } =
  require('../src/ui/components/task-panel.js');
const { renderOrderCard } = require('../src/ui/components/order-card.js');
const { renderTaskRow } = require('../src/ui/components/task-row.js');

const body = [
  'ui-01 [assigned] [task#5] order-card wire',
  'brainGAS [order] [task#2] sobai kaj koro',
  'api-02 [working] [task#9] message_id link',
  'brainGAS [working] [task#7] [task#9] body intact',
  'ui-02 [done] [task#1] message-list planner',
  'design-02 [assigned] legacy line no id',
  'ui-01 [assigned] [task#5] duplicate refetch',
  'not a task line',
  '',
  'security-02 [queued] [task#3] reply integrity'
].join('\n');

const plan = planTaskPanel(body);

// Partition mirrors the PAGE split: brainGAS lines are owner orders.
assert.deepStrictEqual(plan.orders.map((e) => e.taskId), [7, 2]);
assert.strictEqual(plan.orders[0].kind, 'order');
assert.strictEqual(plan.orders[0].task, '[task#9] body intact');
assert.strictEqual(plan.orderCount, 2);
assert.strictEqual(plan.hasOrders, true);

// Engineer tasks: working, then assigned/queued by id, legacy
// id-less after known ids in its band, done last.
assert.deepStrictEqual(plan.tasks.map((e) => e.agent),
  ['api-02', 'security-02', 'ui-01', 'design-02', 'ui-02']);
assert.strictEqual(plan.taskCount, 5);
assert.strictEqual(plan.totalCount, 7);
assert.strictEqual(plan.isEmpty, false);

// Duplicate taskId keeps first occurrence; malformed counted,
// blank line ignored (not invalid).
assert.strictEqual(plan.duplicateCount, 1);
assert.strictEqual(plan.invalidCount, 1);
assert.strictEqual(plan.tasks[2].task, 'order-card wire');

// Attrs come from task-line: anchor for known ids, none for legacy,
// and never a jump hook (task id is not a message id).
assert.strictEqual(plan.orders[0].attrs,
  ' data-task-id="7" data-order-id="7"');
const legacy = plan.tasks.find((e) => e.agent === 'design-02');
assert.strictEqual(legacy.taskId, 0);
assert.strictEqual(legacy.attrs, '');
for (const e of plan.orders.concat(plan.tasks)) {
  assert(!e.attrs.includes('jump'), e.attrs);
  assert(!('index' in e), 'sort index leaked');
}

// Wiring: planned entries feed the existing renderers unchanged.
const card = renderOrderCard({
  id: plan.orders[1].taskId, text: plan.orders[1].task,
  agent: plan.orders[1].agent
});
assert(card.includes('data-order-id="2"'), card);
assert(card.includes('>sobai kaj koro<'), card);
const row = renderTaskRow(plan.tasks[0]);
assert(row.includes('api-02') && row.includes('message_id link'), row);

// Array input, custom owner, unknown status band, stable tiebreak.
const custom = planTaskPanel([
  'lead [order] [task#4] first',
  'ui-02 [blocked] [task#6] waiting on api',
  'ui-02 [blocked] [task#8] also waiting'
], { ownerAgent: 'lead' });
assert.deepStrictEqual(custom.orders.map((e) => e.taskId), [4]);
assert.deepStrictEqual(custom.tasks.map((e) => e.taskId), [6, 8]);
assert.strictEqual(statusPriority('working'), 0);
assert.strictEqual(statusPriority('assigned'), 1);
assert.strictEqual(statusPriority('blocked'), 2);
assert.strictEqual(statusPriority('done'), 3);

// Injected parser wins (PAGE bundled copy seam).
let calls = 0;
const injected = planTaskPanel('x [assigned] [task#1] kaj', {
  taskLine: {
    parseTaskLine(line) {
      calls += 1;
      return { agent: 'x', status: 'assigned', taskId: 1, task: 'kaj' };
    },
    taskIdAttrs() { return ' data-task-id="1" data-order-id="1"'; }
  }
});
assert.strictEqual(calls, 1);
assert.strictEqual(injected.taskCount, 1);

// Garbage in, safe empty plan out; input array never mutated.
for (const bad of [null, undefined, 42, '', []]) {
  const p = planTaskPanel(bad);
  assert.deepStrictEqual(p.orders, []);
  assert.deepStrictEqual(p.tasks, []);
  assert.strictEqual(p.isEmpty, true);
  assert.strictEqual(p.invalidCount, 0);
}
const lines = ['ui-02 [done] [task#1] a', 'ui-01 [working] [task#2] b'];
planTaskPanel(lines);
assert.deepStrictEqual(lines,
  ['ui-02 [done] [task#1] a', 'ui-01 [working] [task#2] b']);

console.log('task-panel-ok');
