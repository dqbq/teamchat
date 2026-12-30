'use strict';
/* PAGE agent-row-name-title
   wiring guard (ui-49):
   src/ui/components/agent-
   row-name-title-ui49.js
   wired into PAGE. ui-24
   titled the whole agent
   row, ui-31 the Name input
   and ui-48 the role span,
   but the name span carried
   only the bare name, clipped
   with an ellipsis, so hover
   on the name never spelled
   out that it is the agent
   name. PAGE now puts the
   label only in the name
   span title; visible name,
   CSS and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/agent-row-name-title-ui49.js', 'utf8');
const arn = require(
  '../src/ui/components/agent-row-name-title-ui49.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid names, malformed inputs
assert.strictEqual(arn.agentRowNameTitle('ui-49'),
  'Agent name: ui-49');
assert.strictEqual(arn.agentRowNameTitle(' brainGAS '),
  'Agent name: brainGAS');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(arn.agentRowNameTitle(bad), '',
    'malformed name must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'agent-row-name-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// name span title, visible name intact
assert(page.includes(
  "function arnTitle(n){return typeof n=='string'" +
  "&&n.trim()?'Agent name: '+n.trim():''}"),
  'PAGE arnTitle must mirror the module');
assert(page.includes(
  "'<span class=\"tc-agent-row__name\" title=\"'+esc(arnTitle(n))" +
  "+'\">'+esc(n)+'</span>'"),
  'agent name span must carry arnTitle title beside its name');
assert(!page.includes('.tc-agent-row-name-title'),
  'new visible agent-row-name-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-agent-row-name-title-ui49-ok');
