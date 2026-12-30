'use strict';
/* PAGE task-text-title
   wiring guard (ui-54):
   src/ui/components/task-
   text-title-ui54.js wired
   into PAGE. ui-46 titled
   the task status and ui-47
   its agent, and the row
   itself is titled, but the
   task text span carried no
   title, so hover never
   spelled out that the text
   is the task itself. PAGE
   now puts the label only in
   the task span title, in
   both the agent row and the
   agentless fallback; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-text-title-ui54.js', 'utf8');
const ttx = require(
  '../src/ui/components/task-text-title-ui54.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid texts, malformed inputs
assert.strictEqual(ttx.taskTextTitle('ship it'),
  'Task text: ship it');
assert.strictEqual(ttx.taskTextTitle(' ship it '),
  'Task text: ship it');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(ttx.taskTextTitle(bad), '',
    'malformed text must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-text-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// task span title, visible text intact
assert(page.includes(
  "function ttxTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Task text: '+x.trim():''}"),
  'PAGE ttxTitle must mirror the module');
assert(page.includes(
  "+'<span class=\"tc-task-row__task\" title=\"'+esc(ttxTitle(p.x))" +
  "+'\">'+esc(p.x)+'</span></div>'"),
  'agent task span must carry ttxTitle title beside its text');
assert(page.includes(
  ":'<div class=\"tc-task-row\"><span class=\"tc-task-row__task\"" +
  " title=\"'+esc(ttxTitle(p.x))+'\">'+esc(p.x)+'</span></div>'"),
  'agentless task span must carry ttxTitle title beside its text');
assert(!page.includes('.tc-task-text-title'),
  'new visible task-text-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-text-title-ui54-ok');
