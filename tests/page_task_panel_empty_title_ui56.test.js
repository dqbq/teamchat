'use strict';
/* PAGE task-panel-empty-title
   wiring guard (ui-56):
   src/ui/components/task-
   panel-empty-title-ui56.js
   wired into PAGE. ui-55
   titled the section heading,
   but the tc-task-panel__empty
   span ("no tasks") carried
   no title, so hover never
   spelled out that the panel
   is empty of owner orders
   and engineer tasks. PAGE now
   puts the label only in the
   empty span title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-panel-empty-title-ui56.js', 'utf8');
const tpe = require(
  '../src/ui/components/task-panel-empty-title-ui56.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid empty text, malformed inputs
assert.strictEqual(tpe.taskPanelEmptyTitle('no tasks'),
  'Task panel: no tasks');
assert.strictEqual(tpe.taskPanelEmptyTitle(' no tasks '),
  'Task panel: no tasks');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(tpe.taskPanelEmptyTitle(bad), '',
    'malformed empty text must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-panel-empty-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// empty span title, visible text intact
assert(page.includes(
  "function tpeTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Task panel: '+x.trim():''}"),
  'PAGE tpeTitle must mirror the module');
assert(page.includes(
  "'<span class=\"tc-task-panel__empty\" title=\"'" +
  "+esc(tpeTitle('no tasks'))+'\">no tasks</span>'"),
  'empty span must carry tpeTitle title beside its text');
assert(!page.includes('.tc-task-panel-empty-title'),
  'new visible task-panel-empty-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-panel-empty-title-ui56-ok');
