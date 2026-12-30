'use strict';
/* PAGE order-card-label-title
   wiring guard (ui-57):
   src/ui/components/order-
   card-label-title-ui57.js
   wired into PAGE. ui-56
   titled the task panel empty
   span, but the tc-order-card
   __label span ("Owner order")
   carried no title, so hover
   never spelled out that this
   card is an owner order, not
   an engineer task. PAGE now
   puts the label only in the
   label span title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/order-card-label-title-ui57.js', 'utf8');
const ocl = require(
  '../src/ui/components/order-card-label-title-ui57.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid label, malformed inputs
assert.strictEqual(ocl.orderCardLabelTitle('Owner order'),
  'Order card label: Owner order');
assert.strictEqual(ocl.orderCardLabelTitle(' Owner order '),
  'Order card label: Owner order');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(ocl.orderCardLabelTitle(bad), '',
    'malformed label must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'order-card-label-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// label span title, visible text intact
assert(page.includes(
  "function oclTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Order card label: '+x.trim():''}"),
  'PAGE oclTitle must mirror the module');
assert(page.includes(
  "'<header class=\"tc-order-card__head\" title=\"'" +
  `+esc(ochTitle('Owner order',badge(p.s)))+'">` +
  "<span class=\"tc-order-card__label\" title=\"'" +
  "+esc(oclTitle('Owner order'))+'\">Owner order</span>'"),
  'label span must carry oclTitle title beside its text');
assert(!page.includes('.tc-order-card-label-title'),
  'new visible order-card-label-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-order-card-label-title-ui57-ok');
