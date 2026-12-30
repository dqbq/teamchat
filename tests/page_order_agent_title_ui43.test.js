'use strict';
/* PAGE order-agent-title wiring
   guard (ui-43): src/ui/
   components/order-agent-
   title-ui43.js wired into
   PAGE. ui-39 titled the order
   card, ui-41 its status badge
   and ui-42 its footer room
   span, but the footer agent
   span carried only the bare
   agent name, so hover never
   spelled out that the name is
   the agent the order is
   assigned to. PAGE now puts
   the label only in the agent
   span title; visible name,
   card aria-label, CSS and
   layout unchanged (owner
   #1566 design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/order-agent-title-ui43.js', 'utf8');
const oa = require(
  '../src/ui/components/order-agent-title-ui43.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: agent names and malformed inputs
assert.strictEqual(oa.orderAgentTitle('brainGAS'),
  'Order agent: brainGAS');
assert.strictEqual(oa.orderAgentTitle('ui-43'),
  'Order agent: ui-43');
for (const bad of ['', null, undefined, 0, 1, {}, []]) {
  assert.strictEqual(oa.orderAgentTitle(bad), '',
    'malformed agent name must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'order-agent-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// agent span title, card aria-label + visible name intact
assert(page.includes(
  "function oaTitle(x){return x?'Order agent: '+x:''}"),
  'PAGE oaTitle must mirror the module');
assert(page.includes(
  '<span class="tc-order-card__agent" title="' +
  "'+esc(oaTitle(p.a))+'\">" + "'+esc(p.a)+'</span>'"),
  'order agent span must carry oaTitle title beside its name');
assert(!page.includes('.tc-order-agent-title'),
  'new visible order-agent-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-order-agent-title-ui43-ok');
