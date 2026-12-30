'use strict';
/* PAGE order-card-title wiring
   guard (ui-39): src/ui/
   components/order-card-title-
   ui39.js wired into PAGE.
   Task rows carry title and
   aria-label, but the owner
   order card carried only
   aria-label, so hover never
   spelled out the order with
   its status. PAGE now puts
   the label only in the card
   title; visible card,
   aria-label, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/order-card-title-ui39.js', 'utf8');
const oc = require(
  '../src/ui/components/order-card-title-ui39.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: with status, without, malformed inputs
assert.strictEqual(oc.orderCardTitle('ship it', 'Working'),
  'Owner order (Working): ship it');
assert.strictEqual(oc.orderCardTitle('ship it', 'Order received'),
  'Owner order (Order received): ship it');
assert.strictEqual(oc.orderCardTitle('ship it', ''),
  'Owner order: ship it');
assert.strictEqual(oc.orderCardTitle('ship it'),
  'Owner order: ship it');
assert.strictEqual(oc.orderCardTitle('ship it', null),
  'Owner order: ship it');
for (const bad of ['', null, undefined, 0, 1, {}, []]) {
  assert.strictEqual(oc.orderCardTitle(bad, 'Working'), '',
    'malformed order text must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'order-card-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// card title, aria-label + visible card intact
assert(page.includes(
  "function ocTitle(x,s){return x?'Owner order'+" +
  "(s?' ('+s+')':'')+': '+x:''}"),
  'PAGE ocTitle must mirror the module');
assert(page.includes(
  '<article class="tc-order-card" aria-label="' +
  '\'+esc(\'Owner order: \'+p.x)+\'" title="' +
  '\'+esc(ocTitle(p.x,badge(p.s)))+\'">'),
  'order card must carry ocTitle title beside aria-label');
assert(page.includes('tc-order-card__label" title="\'' +
  "+esc(oclTitle('Owner order'))+'\">Owner order</span>'"),
  'visible order label must stay intact');
assert(!page.includes('.tc-order-card-title'),
  'new visible order-card-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-order-card-title-ui39-ok');
