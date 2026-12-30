'use strict';
/* PAGE order-badge-label-title
   wiring guard (ui-58):
   src/ui/components/order-
   badge-label-title-ui58.js
   wired into PAGE. ui-57
   titled the order-card label
   span, but the tc-badge
   __label span inside the
   badge carried no title, so
   hover on the badge text
   never spelled out that it
   is the order status badge,
   not the order label. PAGE
   now puts the label only in
   the badge label span title;
   visible text, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/order-badge-label-title-ui58.js', 'utf8');
const obl = require(
  '../src/ui/components/order-badge-label-title-ui58.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid label, malformed inputs
assert.strictEqual(obl.orderBadgeLabelTitle('Working'),
  'Order badge label: Working');
assert.strictEqual(obl.orderBadgeLabelTitle(' Done '),
  'Order badge label: Done');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(obl.orderBadgeLabelTitle(bad), '',
    'malformed label must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'order-badge-label-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// badge label span title, visible text intact
assert(page.includes(
  "function oblTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Order badge label: '+x.trim():''}"),
  'PAGE oblTitle must mirror the module');
assert(page.includes(
  "'<span class=\"tc-badge__label\" title=\"'" +
  "+esc(oblTitle(badge(p.s)))+'\">'+esc(badge(p.s))" +
  "+'</span></span></header>'"),
  'badge label span must carry oblTitle title beside its text');
assert(!page.includes('.tc-order-badge-label-title'),
  'new visible order-badge-label-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-order-badge-label-title-ui58-ok');
