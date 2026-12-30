'use strict';
/* PAGE order-badge-title wiring
   guard (ui-41): src/ui/
   components/order-badge-
   title-ui41.js wired into
   PAGE. ui-39 titled the order
   card, but its status badge
   carried only the bare word,
   so hover never spelled out
   that the word is the order
   status. PAGE now puts the
   label only in the badge
   title; visible badge, card
   aria-label, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/order-badge-title-ui41.js', 'utf8');
const ob = require(
  '../src/ui/components/order-badge-title-ui41.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: status labels and malformed inputs
assert.strictEqual(ob.orderBadgeTitle('Order received'),
  'Order status: Order received');
assert.strictEqual(ob.orderBadgeTitle('Working'),
  'Order status: Working');
assert.strictEqual(ob.orderBadgeTitle('Done'),
  'Order status: Done');
for (const bad of ['', null, undefined, 0, 1, {}, []]) {
  assert.strictEqual(ob.orderBadgeTitle(bad), '',
    'malformed status label must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'order-badge-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// badge title, card aria-label + visible badge intact
assert(page.includes(
  "function obTitle(x){return x?'Order status: '+x:''}"),
  'PAGE obTitle must mirror the module');
assert(page.includes(
  '\'" title="\'+esc(obTitle(badge(p.s)))+\'">' +
  '<span class="tc-badge__label" title="\'+esc(oblTitle(badge(p.s)))+\'">\''),
  'order badge must carry obTitle title beside its label');
assert(!page.includes('.tc-order-badge-title'),
  'new visible order-badge-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-order-badge-title-ui41-ok');
