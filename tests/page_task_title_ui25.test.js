'use strict';
/* PAGE task-title wiring guard (ui-25):
   src/ui/components/task-title-ui25.js
   wired into PAGE. ui-24 gave the agent
   row the full name/role on hover, but
   the engineer task row clips the agent
   name with an ellipsis, its aria-label
   names the full task, and a hover
   showed nothing: a long agent name was
   unreadable without a screen reader.
   PAGE now puts the full label only in
   the task row title ("Task for
   <agent>, status <status>: <task>");
   the existing aria-label, visible
   agent/status/task, CSS and layout
   are unchanged (owner #1566 gate).
   Static guard + pure units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/task-title-ui25.js', 'utf8');
const tt = require('../src/ui/components/task-title-ui25.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: full task kept, never truncated here
const long = 'z'.repeat(200);
assert.strictEqual(tt.taskTitle('ui-25', 'working', long),
  'Task for ui-25, status working: ' + long);
assert.strictEqual(tt.taskTitle('ui-25', '', 'ship it'),
  'Task for ui-25: ship it');
for (const bad of ['', null, undefined, 0, 42, {}]) {
  assert.strictEqual(tt.taskTitle(bad, 'working', 'x'), '',
    'bad agent must yield empty title: ' + String(bad));
  assert.strictEqual(tt.taskTitle('ui-25', 'working', bad), '',
    'bad task must yield empty title: ' + String(bad));
}
for (const bad of [null, undefined, 0, 42, {}]) {
  assert.strictEqual(tt.taskTitle('ui-25', bad, 'x'), '',
    'bad status must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in
// the task row title, aria/visible unchanged
assert(page.includes(
  "function tkTitle(a,s,x){return a&&x?" +
  "'Task for '+a+(s?', status '+s:'')+': '+x:''}"),
  'PAGE tkTitle must mirror the module');
assert(page.includes(
  `'<div class="tc-task-row" aria-label="'+` +
  `esc(p.a+', '+p.s+': '+p.x)+'" title="'+` +
  `esc(tkTitle(p.a,p.s,p.x))+'">` +
  `<span class="tc-task-row__agent" title="'+esc(taTitle(p.a))+'">'+esc(p.a)+'</span>'`),
  'task row must carry title, aria/agent unchanged');
assert(page.includes(
  `'<span class="tc-task-row__status" title="'+esc(tsTitle(p.s))+'">'+esc(p.s)+'</span>'`),
  'visible status span must render the same status');
assert(page.includes(
  `+'<span class="tc-task-row__task" title="'+esc(ttxTitle(p.x))+'">'+esc(p.x)+'</span></div>`),
  'visible task span must render the same task');
// agentless fallback keeps task span title (ui-54), task only
assert(page.includes(
  `:'<div class="tc-task-row">` +
  `<span class="tc-task-row__task" title="'+esc(ttxTitle(p.x))+'">'+esc(p.x)+'</span></div>'`),
  'agentless task line lost __task fallback');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-task-row__title'),
  'new visible task-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-title-ui25-ok');
