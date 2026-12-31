'use strict';
/* PAGE agent-list-title
   wiring guard (ui-85):
   src/ui/components/agent-
   list-title-ui85.js wired
   into PAGE. ui-29 titled
   the Agents heading with
   its count and ui-24 each
   agent row, but the
   id=agents list wrapper
   itself carried none, so
   hover in the gaps between
   agent rows never spelled
   out the list together
   with the count. PAGE now
   puts the label only in
   the wrapper title;
   visible text, CSS and
   layout unchanged (owner
   #1566 design gate).
   Static guard + pure
   units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/agent-list-title-ui85.js', 'utf8');
const alt = require(
  '../src/ui/components/agent-list-title-ui85.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: heading+count labelled, trimmed, malformed no title
assert.strictEqual(alt.agentListTitle('Agents', 2),
  'Agent list: Agents (2 agents)');
assert.strictEqual(alt.agentListTitle('Agents', 1),
  'Agent list: Agents (1 agent)');
assert.strictEqual(alt.agentListTitle('  Agents  ', 0),
  'Agent list: Agents (0 agents)');
assert.strictEqual(alt.agentListTitle('Agents', -1),
  'Agent list: Agents');
assert.strictEqual(alt.agentListTitle('Agents', 1.5),
  'Agent list: Agents');
assert.strictEqual(alt.agentListTitle('Agents', '2'),
  'Agent list: Agents');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(alt.agentListTitle(bad, 2), '',
    'bad heading must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'agent-list-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// wrapper title, visible rows/count rendering intact
assert(page.includes(
  "function alTitle(t,n){return typeof t=='string'&&t.trim()" +
  "?'Agent list: '+t.trim()+((typeof n=='number'&&isFinite(n)" +
  "&&Math.floor(n)==n&&n>=0)?' ('+n+(n==1?' agent':' agents')+')':''):''}"),
  'PAGE alTitle must mirror the module');
assert(page.includes(
  "<div id=agents title='Agent list: Agents'>"),
  'agents wrapper must carry initial alTitle title');
assert(page.includes(
  "agents.title=alTitle('Agents',ls.length);"),
  'loadAgents must refresh wrapper title with the count');
assert(!page.includes('.tc-agent-list'),
  'new visible agent-list styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-agent-list-title-ui85-ok');
