'use strict';
/* PAGE task-count-title wiring guard
   (ui-30): src/ui/components/
   task-count-title-ui30.js wired
   into PAGE. ui-29 titled the Agents
   head count, but the Tasks / Orders
   head is a bare heading with no
   count and a hover showed nothing.
   PAGE now puts the full order/task
   breakdown only in the heading
   title ("1 order, 2 tasks"); the
   visible heading, CSS and layout
   are unchanged (owner #1566
   design gate). Static guard +
   pure units; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-count-title-ui30.js', 'utf8');
const tc = require(
  '../src/ui/components/task-count-title-ui30.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: singular/plural exact, never faked
assert.strictEqual(tc.taskCountTitle(0, 0), '0 orders, 0 tasks');
assert.strictEqual(tc.taskCountTitle(1, 1), '1 order, 1 task');
assert.strictEqual(tc.taskCountTitle(1, 2), '1 order, 2 tasks');
assert.strictEqual(tc.taskCountTitle(3, 1), '3 orders, 1 task');
assert.strictEqual(tc.taskCountTitle(12345, 678),
  '12345 orders, 678 tasks');
for (const bad of [[-1, 0], [0, -1], [1.5, 0], [0, 1.5],
                   ['1', 0], [0, '1'], ['', 0], [null, 0],
                   [0, undefined], [NaN, 0], [{}, 0]]) {
  assert.strictEqual(tc.taskCountTitle(bad[0], bad[1]), '',
    'bad count must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-count-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// heading title, visible heading unchanged
assert(page.includes(
  "function tcTitle(o,t){return (o==1?'1 order':o+' orders')+', '+(t==1?'1 task':t+' tasks')}"),
  'PAGE tcTitle must mirror the module');
assert(page.includes(
  "<h3 id=taskshead style='margin-top:16px' title='0 orders, 0 tasks'>Tasks / Orders</h3>"),
  'Tasks heading must carry title, visible text unchanged');
assert(page.includes(
  'taskshead.title=tcTitle(ord.length,tsk.length);'),
  'loadTasks() must update heading title with the split');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-task-count-title'),
  'new visible task-count-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-count-title-ui30-ok');
