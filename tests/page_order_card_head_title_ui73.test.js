'use strict';
/* PAGE order-card-head-title
   wiring guard (ui-73):
   src/ui/components/order-
   card-head-title-ui73.js
   wired into PAGE. ui-57
   titled the label span and
   ui-41 its status badge,
   but the tc-order-card__head
   header wrapper itself
   carried none, so hover
   between those pieces never
   spelled out the order
   header together. PAGE now
   puts the label only in
   the header title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/order-card-head-title-ui73.js', 'utf8');
const och = require(
  '../src/ui/components/order-card-head-title-ui73.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: label+status labelled, trimmed, malformed no title
assert.strictEqual(och.orderCardHeadTitle('Owner order', 'Working'),
  'Order header: Owner order (Working)');
assert.strictEqual(och.orderCardHeadTitle('  Owner order  ', null),
  'Order header: Owner order');
assert.strictEqual(och.orderCardHeadTitle('Owner order', '   '),
  'Order header: Owner order');
assert.strictEqual(och.orderCardHeadTitle('Owner order', 42),
  'Order header: Owner order');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(och.orderCardHeadTitle(bad, 'Working'), '',
    'bad label must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'order-card-head-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// header title, visible label/badge rendering intact
assert(page.includes(
  "function ochTitle(l,s){return typeof l=='string'&&l.trim()" +
  "?(typeof s=='string'&&s.trim()?'Order header: '+l.trim()" +
  "+' ('+s.trim()+')':'Order header: '+l.trim()):''}"),
  'PAGE ochTitle must mirror the module');
assert(page.includes(
  '<header class="tc-order-card__head" title="' +
  `'+esc(ochTitle('Owner order',badge(p.s)))+'"><span class="tc-order-card__label" title="'`),
  'header must carry ochTitle title beside its pieces');
assert(!page.includes('.tc-order-card-head-title'),
  'new visible order-card-head-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-order-card-head-title-ui73-ok');
