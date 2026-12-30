'use strict';
/* PAGE task-agent-title
   wiring guard (ui-47):
   src/ui/components/task-
   agent-title-ui47.js wired
   into PAGE. ui-25 titled the
   whole task row and ui-46
   the status span, but the
   agent span carried only
   the bare agent name, so
   hover never spelled out
   that the name is the task
   agent. PAGE now puts the
   label only in the agent
   span title; visible agent,
   CSS and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-agent-title-ui47.js', 'utf8');
const ta = require(
  '../src/ui/components/task-agent-title-ui47.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid agents, malformed inputs
assert.strictEqual(ta.taskAgentTitle('ui-47'),
  'Task agent: ui-47');
assert.strictEqual(ta.taskAgentTitle(' db-46 '),
  'Task agent: db-46');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(ta.taskAgentTitle(bad), '',
    'malformed agent must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-agent-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// agent span title, visible agent intact
assert(page.includes(
  "function taTitle(a){return typeof a=='string'" +
  "&&a.trim()?'Task agent: '+a.trim():''}"),
  'PAGE taTitle must mirror the module');
assert(page.includes(
  "'\"><span class=\"tc-task-row__agent\" title=\"'+esc(taTitle(p.a))" +
  "+'\">'+esc(p.a)+'</span>'"),
  'task agent span must carry taTitle title beside its name');
assert(!page.includes('.tc-task-agent-title'),
  'new visible task-agent-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-agent-title-ui47-ok');
