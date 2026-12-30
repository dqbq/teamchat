'use strict';
/* PAGE agent-title wiring guard (ui-24):
   src/ui/components/agent-title-ui24.js
   wired into PAGE. ui-23 gave the room
   button the full topic on hover, but
   the agent row clips name and role
   with an ellipsis (role hidden on
   narrow screens), its aria-label
   names the full agent, and a hover
   showed nothing: a long role was
   unreadable without a screen reader.
   PAGE now puts the full label only in
   the agent row title ("Agent <name>,
   <role>"); the existing aria-label,
   visible name/role, CSS and layout
   are unchanged (owner #1566 gate).
   Static guard + pure units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/agent-title-ui24.js', 'utf8');
const at = require('../src/ui/components/agent-title-ui24.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: full role kept, never truncated here
const long = 'z'.repeat(200);
assert.strictEqual(at.agentTitle('ui-24', long),
  'Agent ui-24, ' + long);
assert.strictEqual(at.agentTitle('brainGAS', 'leader'),
  'Agent brainGAS, leader');
assert.strictEqual(at.agentTitle('brainGAS', ''),
  'Agent brainGAS');
for (const bad of ['', null, undefined, 0, 42, {}]) {
  assert.strictEqual(at.agentTitle(bad, 'role'), '',
    'bad name must yield empty title: ' + String(bad));
}
for (const bad of [null, undefined, 0, 42, {}]) {
  assert.strictEqual(at.agentTitle('ui-24', bad), '',
    'bad role must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'agent-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in
// the agent row title, aria/visible unchanged
assert(page.includes(
  "function agTitle(n,r){return n?" +
  "'Agent '+n+(r?', '+r:''):''}"),
  'PAGE agTitle must mirror the module');
assert(page.includes(
  `'<div class="tc-agent-row" aria-label="'+esc(n+(r?', '+r:''))+'` +
  `" title="'+esc(agTitle(n,r))+'">` +
  `<span class="tc-agent-row__name" title="'+esc(arnTitle(n))+'">'+esc(n)+'</span>'`),
  'agent row must carry title, aria/name unchanged');
assert(page.includes(
  `'<span class="tc-agent-row__role" title="'+esc(arTitle(r))+'">'+esc(r)+'</span>'`),
  'visible role span must render the same role');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-agent-row__title'),
  'new visible agent-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-agent-title-ui24-ok');
