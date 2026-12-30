'use strict';
/* PAGE order-card-text-title
   wiring guard (ui-53):
   src/ui/components/order-
   card-text-title-ui53.js
   wired into PAGE. ui-39
   titled the order card,
   ui-41 its badge, ui-42 its
   room and ui-43 its agent,
   but the order text
   paragraph carried no title,
   so hover never spelled out
   that the text is the owner
   order itself. PAGE now puts
   the label only in the text
   paragraph title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/order-card-text-title-ui53.js', 'utf8');
const oct = require(
  '../src/ui/components/order-card-text-title-ui53.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid texts, malformed inputs
assert.strictEqual(oct.orderCardTextTitle('ship it'),
  'Owner order text: ship it');
assert.strictEqual(oct.orderCardTextTitle(' ship it '),
  'Owner order text: ship it');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(oct.orderCardTextTitle(bad), '',
    'malformed text must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'order-card-text-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// text paragraph title, visible text intact
assert(page.includes(
  "function octTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Owner order text: '+x.trim():''}"),
  'PAGE octTitle must mirror the module');
assert(page.includes(
  "<p class=\"tc-order-card__text\" title=\"'+esc(octTitle(p.x))" +
  "+'\">'+esc(p.x)+'</p>'"),
  'order text paragraph must carry octTitle title beside its text');
assert(!page.includes('.tc-order-card-text-title'),
  'new visible order-card-text-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-order-card-text-title-ui53-ok');
