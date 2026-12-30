'use strict';
/* PAGE task-panel-list-title
   wiring guard (ui-81):
   src/ui/components/task-
   panel-list-title-ui81.js
   wired into PAGE. ui-79
   titled the section
   wrapper, ui-76 its head,
   ui-55 its heading and
   ui-44 its count span, but
   the tc-task-panel__list
   wrapper itself carried
   none, so hover in the
   gaps between its rows
   never spelled out the
   list together. PAGE now
   puts the label only in
   the list title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-panel-list-title-ui81.js', 'utf8');
const tpl = require(
  '../src/ui/components/task-panel-list-title-ui81.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: heading+count labelled, trimmed, malformed no title
assert.strictEqual(tpl.taskPanelListTitle('Owner orders', 'orders', 2),
  'Task panel list: Owner orders (2 owner orders)');
assert.strictEqual(tpl.taskPanelListTitle('Engineer tasks', 'tasks', 1),
  'Task panel list: Engineer tasks (1 engineer task)');
assert.strictEqual(tpl.taskPanelListTitle('  Owner orders  ', 'orders', 0),
  'Task panel list: Owner orders (0 owner orders)');
assert.strictEqual(tpl.taskPanelListTitle('Owner orders', 'bogus', 2),
  'Task panel list: Owner orders');
assert.strictEqual(tpl.taskPanelListTitle('Owner orders', 'orders', -1),
  'Task panel list: Owner orders');
assert.strictEqual(tpl.taskPanelListTitle('Owner orders', 'orders', 1.5),
  'Task panel list: Owner orders');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(tpl.taskPanelListTitle(bad, 'orders', 2), '',
    'bad heading must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-panel-list-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// list title, visible heading/count rendering intact
assert(page.includes(
  "function tplTitle(t,k,n){return typeof t=='string'&&t.trim()" +
  "?'Task panel list: '+t.trim()+(((k=='orders'||k=='tasks')" +
  "&&typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)" +
  "?' ('+n+(k=='orders'?(n==1?' owner order':' owner orders')" +
  ":(n==1?' engineer task':' engineer tasks'))+')':''):''}"),
  'PAGE tplTitle must mirror the module');
assert(page.includes(
  '<div class="tc-task-panel__list" title="' +
  `'+esc(tplTitle(title,kind,n))+'">` + "'+html+'</div></section>"),
  'list must carry tplTitle title beside its rows');
assert(!page.includes('.tc-task-panel-list-title'),
  'new visible task-panel-list-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-panel-list-title-ui81-ok');
