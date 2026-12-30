'use strict';
/* PAGE task-status-title
   wiring guard (ui-46):
   src/ui/components/task-
   status-title-ui46.js wired
   into PAGE. ui-25 titled the
   whole task row, but the
   status span carried only
   the bare status word, so
   hover never spelled out
   that the word is the task
   status. PAGE now puts the
   label only in the status
   span title; visible status,
   CSS and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-status-title-ui46.js', 'utf8');
const ts = require(
  '../src/ui/components/task-status-title-ui46.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid statuses, malformed inputs
assert.strictEqual(ts.taskStatusTitle('working'),
  'Task status: working');
assert.strictEqual(ts.taskStatusTitle(' done '),
  'Task status: done');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(ts.taskStatusTitle(bad), '',
    'malformed status must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-status-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// status span title, visible status intact
assert(page.includes(
  "function tsTitle(s){return typeof s=='string'" +
  "&&s.trim()?'Task status: '+s.trim():''}"),
  'PAGE tsTitle must mirror the module');
assert(page.includes(
  "'<span class=\"tc-task-row__status\" title=\"'+esc(tsTitle(p.s))" +
  "+'\">'+esc(p.s)+'</span>'"),
  'task status span must carry tsTitle title beside its word');
assert(!page.includes('.tc-task-status-title'),
  'new visible task-status-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-status-title-ui46-ok');
