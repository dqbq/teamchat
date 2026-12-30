'use strict';
/* PAGE agent-role-title
   wiring guard (ui-48):
   src/ui/components/agent-
   role-title-ui48.js wired
   into PAGE. ui-24 titled the
   whole agent row and ui-31
   the Name input, but the
   role span carried only the
   bare role, clipped with an
   ellipsis, so hover on the
   role never spelled out that
   it is the agent role. PAGE
   now puts the label only in
   the role span title; visible
   role, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/agent-role-title-ui48.js', 'utf8');
const ar = require(
  '../src/ui/components/agent-role-title-ui48.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid roles, malformed inputs
assert.strictEqual(ar.agentRoleTitle('leader'),
  'Agent role: leader');
assert.strictEqual(ar.agentRoleTitle(' ui engineer '),
  'Agent role: ui engineer');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(ar.agentRoleTitle(bad), '',
    'malformed role must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'agent-role-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// role span title, visible role intact
assert(page.includes(
  "function arTitle(r){return typeof r=='string'" +
  "&&r.trim()?'Agent role: '+r.trim():''}"),
  'PAGE arTitle must mirror the module');
assert(page.includes(
  "'<span class=\"tc-agent-row__role\" title=\"'+esc(arTitle(r))" +
  "+'\">'+esc(r)+'</span>'"),
  'agent role span must carry arTitle title beside its role');
assert(!page.includes('.tc-agent-role-title'),
  'new visible agent-role-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-agent-role-title-ui48-ok');
