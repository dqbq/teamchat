'use strict';
/* PAGE task-panel-title
   wiring guard (ui-87):
   src/ui/components/task-
   panel-title-ui87.js wired
   into PAGE. ui-30 titled
   the Tasks / Orders
   heading with the counts,
   ui-76/ui-79/ui-81 its
   section heads, sections
   and lists, but the
   id=tasks panel wrapper
   itself carried none, so
   hover in the gaps between
   sections never spelled
   out the panel together
   with both counts. PAGE
   now puts the label only
   in the wrapper title;
   visible text, CSS and
   layout unchanged (owner
   #1566 design gate).
   Static guard + pure
   units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-panel-title-ui87.js', 'utf8');
const tpt = require(
  '../src/ui/components/task-panel-title-ui87.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: both counts labelled, singulars exact,
// malformed either side yields no title
assert.strictEqual(tpt.taskPanelTitle(0, 0),
  'Task panel: 0 orders, 0 tasks');
assert.strictEqual(tpt.taskPanelTitle(1, 1),
  'Task panel: 1 order, 1 task');
assert.strictEqual(tpt.taskPanelTitle(2, 1),
  'Task panel: 2 orders, 1 task');
assert.strictEqual(tpt.taskPanelTitle(1, 3),
  'Task panel: 1 order, 3 tasks');
for (const bad of [-1, 1.5, '2', '', null, undefined, NaN, Infinity, {}, []]) {
  assert.strictEqual(tpt.taskPanelTitle(bad, 2), '',
    'bad order count must yield empty title: ' + String(bad));
  assert.strictEqual(tpt.taskPanelTitle(2, bad), '',
    'bad task count must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-panel-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// wrapper title, visible heading rendering intact
assert(page.includes(
  "function tpanelTitle(o,t){return typeof o=='number'&&isFinite(o)" +
  "&&Math.floor(o)==o&&o>=0&&typeof t=='number'&&isFinite(t)" +
  "&&Math.floor(t)==t&&t>=0?'Task panel: '+o+(o==1?' order':' orders')" +
  "+', '+t+(t==1?' task':' tasks'):''}"),
  'PAGE tpanelTitle must mirror the module');
assert(page.includes(
  "<div id=tasks class=tc-task-panel " +
  "title='Task panel: 0 orders, 0 tasks'>"),
  'task panel wrapper must carry initial tpanelTitle title');
assert(page.includes(
  'tasks.title=tpanelTitle(ord.length,tsk.length);'),
  'loadTasks must refresh wrapper title with both counts');
assert(page.includes(
  "<h3 id=taskshead style='margin-top:16px' " +
  "title='0 orders, 0 tasks'>Tasks / Orders</h3>"),
  'visible Tasks / Orders heading must stay intact');
assert(!page.includes('.tc-task-panel-title'),
  'new visible task-panel-title styling added');
console.log('page-task-panel-title-ui87-ok');
