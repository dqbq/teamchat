'use strict';
/* PAGE agent-count-title wiring guard
   (ui-29): src/ui/components/
   agent-count-title-ui29.js wired
   into PAGE. ui-28 titled the Rooms
   head count, but the Agents panel
   head is a bare "Agents" heading
   with no count and a hover showed
   nothing. PAGE now puts the full
   label only in the heading title
   ("1 agent" / "N agents"); the
   visible heading, CSS and layout
   are unchanged (owner #1566
   design gate). Static guard +
   pure units; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/agent-count-title-ui29.js', 'utf8');
const ac = require(
  '../src/ui/components/agent-count-title-ui29.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: singular/plural exact, never faked
assert.strictEqual(ac.agentCountTitle(0), '0 agents');
assert.strictEqual(ac.agentCountTitle(1), '1 agent');
assert.strictEqual(ac.agentCountTitle(2), '2 agents');
assert.strictEqual(ac.agentCountTitle(12345), '12345 agents');
for (const bad of [-1, 1.5, '2', '', null, undefined, NaN, {}]) {
  assert.strictEqual(ac.agentCountTitle(bad), '',
    'bad count must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'agent-count-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// heading title, visible heading unchanged
assert(page.includes(
  "function acTitle(n){return n==1?'1 agent':n+' agents'}"),
  'PAGE acTitle must mirror the module');
assert(page.includes(
  "<h3 id=agentshead title='0 agents'>Agents</h3>"),
  'Agents heading must carry title, visible text unchanged');
assert(page.includes(
  'agentshead.title=acTitle(ls.length);'),
  'loadAgents() must update heading title with the agents');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-agent-count-title'),
  'new visible agent-count-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-agent-count-title-ui29-ok');
