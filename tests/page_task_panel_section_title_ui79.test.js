'use strict';
/* PAGE task-panel-section-title
   wiring guard (ui-79):
   src/ui/components/task-
   panel-section-title-ui79.js
   wired into PAGE. ui-76
   titled the section head,
   ui-55 its heading and
   ui-44 its count span, but
   the tc-task-panel__section
   wrapper itself carried
   none, so hover on its
   body or border never
   spelled out the section
   together. PAGE now puts
   the label only in the
   section title; visible text, CSS
   and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-panel-section-title-ui79.js', 'utf8');
const tps = require(
  '../src/ui/components/task-panel-section-title-ui79.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: heading+count labelled, trimmed, malformed no title
assert.strictEqual(tps.taskPanelSectionTitle('Owner orders', 'orders', 2),
  'Task panel section: Owner orders (2 owner orders)');
assert.strictEqual(tps.taskPanelSectionTitle('Engineer tasks', 'tasks', 1),
  'Task panel section: Engineer tasks (1 engineer task)');
assert.strictEqual(tps.taskPanelSectionTitle('  Owner orders  ', 'orders', 0),
  'Task panel section: Owner orders (0 owner orders)');
assert.strictEqual(tps.taskPanelSectionTitle('Owner orders', 'bogus', 2),
  'Task panel section: Owner orders');
assert.strictEqual(tps.taskPanelSectionTitle('Owner orders', 'orders', -1),
  'Task panel section: Owner orders');
assert.strictEqual(tps.taskPanelSectionTitle('Owner orders', 'orders', 1.5),
  'Task panel section: Owner orders');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(tps.taskPanelSectionTitle(bad, 'orders', 2), '',
    'bad heading must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-panel-section-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// section title, visible heading/count rendering intact
assert(page.includes(
  "function tpsTitle(t,k,n){return typeof t=='string'&&t.trim()" +
  "?'Task panel section: '+t.trim()+(((k=='orders'||k=='tasks')" +
  "&&typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)" +
  "?' ('+n+(k=='orders'?(n==1?' owner order':' owner orders')" +
  ":(n==1?' engineer task':' engineer tasks'))+')':''):''}"),
  'PAGE tpsTitle must mirror the module');
assert(page.includes(
  '<section class="tc-task-panel__section ' +
  'tc-task-panel__section--' +
  `'+kind+'" title="'+esc(tpsTitle(title,kind,n))+'">` +
  '<div class="tc-task-panel__head" title="'),
  'section must carry tpsTitle title beside its pieces');
assert(!page.includes('.tc-task-panel-section-title'),
  'new visible task-panel-section-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-panel-section-title-ui79-ok');
