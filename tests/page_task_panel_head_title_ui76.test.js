'use strict';
/* PAGE task-panel-head-title
   wiring guard (ui-76):
   src/ui/components/task-
   panel-head-title-ui76.js
   wired into PAGE. ui-55
   titled the section heading
   and ui-44 its count span,
   but the tc-task-panel__head
   wrapper itself carried
   none, so hover between
   those pieces never spelled
   out the section header
   together. PAGE now puts
   the label only in the head
   title; visible text, CSS
   and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-panel-head-title-ui76.js', 'utf8');
const tph = require(
  '../src/ui/components/task-panel-head-title-ui76.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: heading+count labelled, trimmed, malformed no title
assert.strictEqual(tph.taskPanelHeadTitle('Owner orders', 'orders', 2),
  'Task section header: Owner orders (2 owner orders)');
assert.strictEqual(tph.taskPanelHeadTitle('Engineer tasks', 'tasks', 1),
  'Task section header: Engineer tasks (1 engineer task)');
assert.strictEqual(tph.taskPanelHeadTitle('  Owner orders  ', 'orders', 0),
  'Task section header: Owner orders (0 owner orders)');
assert.strictEqual(tph.taskPanelHeadTitle('Owner orders', 'bogus', 2),
  'Task section header: Owner orders');
assert.strictEqual(tph.taskPanelHeadTitle('Owner orders', 'orders', -1),
  'Task section header: Owner orders');
assert.strictEqual(tph.taskPanelHeadTitle('Owner orders', 'orders', 1.5),
  'Task section header: Owner orders');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(tph.taskPanelHeadTitle(bad, 'orders', 2), '',
    'bad heading must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-panel-head-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// head title, visible heading/count rendering intact
assert(page.includes(
  "function tphTitle(t,k,n){return typeof t=='string'&&t.trim()" +
  "?'Task section header: '+t.trim()+(((k=='orders'||k=='tasks')" +
  "&&typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)" +
  "?' ('+n+(k=='orders'?(n==1?' owner order':' owner orders')" +
  ":(n==1?' engineer task':' engineer tasks'))+')':''):''}"),
  'PAGE tphTitle must mirror the module');
assert(page.includes(
  '<div class="tc-task-panel__head" title="' +
  `'+esc(tphTitle(title,kind,n))+'"><h4 class="tc-task-panel__title" title="`),
  'head must carry tphTitle title beside its pieces');
assert(!page.includes('.tc-task-panel-head-title'),
  'new visible task-panel-head-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-panel-head-title-ui76-ok');
