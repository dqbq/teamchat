'use strict';
/* PAGE order-card-meta-title
   wiring guard (ui-72):
   src/ui/components/order-
   card-meta-title-ui72.js
   wired into PAGE. ui-43
   titled the footer agent
   span and ui-42 its room
   span, but the tc-order-
   card__meta footer wrapper
   itself carried none, so
   hover between those pieces
   never spelled out the
   order origin together.
   PAGE now puts the label
   only in the footer title;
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
  'src/ui/components/order-card-meta-title-ui72.js', 'utf8');
const ocm = require(
  '../src/ui/components/order-card-meta-title-ui72.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: agent+room labelled, trimmed, malformed no title
assert.strictEqual(ocm.orderCardMetaTitle('brainGAS', 'upgrade-lab'),
  'Order origin: brainGAS in upgrade-lab');
assert.strictEqual(ocm.orderCardMetaTitle('  brainGAS  ', null),
  'Order origin: brainGAS');
assert.strictEqual(ocm.orderCardMetaTitle('brainGAS', '   '),
  'Order origin: brainGAS');
assert.strictEqual(ocm.orderCardMetaTitle('brainGAS', 42),
  'Order origin: brainGAS');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(ocm.orderCardMetaTitle(bad, 'upgrade-lab'), '',
    'bad agent must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'order-card-meta-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// footer title, visible agent/room rendering intact
assert(page.includes(
  "function ocmTitle(a,r){return typeof a=='string'&&a.trim()" +
  "?(typeof r=='string'&&r.trim()?'Order origin: '+a.trim()" +
  "+' in '+r.trim():'Order origin: '+a.trim()):''}"),
  'PAGE ocmTitle must mirror the module');
assert(page.includes(
  '<footer class="tc-order-card__meta" title="' +
  `'+esc(ocmTitle(p.a,tasksRoom))+'"><span class="tc-order-card__agent" title="'`),
  'footer must carry ocmTitle title beside its pieces');
assert(!page.includes('.tc-order-card-meta-title'),
  'new visible order-card-meta-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-order-card-meta-title-ui72-ok');
