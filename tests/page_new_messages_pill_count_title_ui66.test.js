'use strict';
/* PAGE new-messages-pill-count-
   title wiring guard (ui-66):
   src/ui/components/new-
   messages-pill-count-title-
   ui66.js wired into PAGE.
   ui-36 titled the pill button,
   but its tc-new-messages-pill
   __count span carried no
   title, so hover on the count
   never spelled out the exact
   unseen total past the 99+
   cap. PAGE now puts the label
   only in the count span
   title; visible text, CSS and
   layout unchanged (owner
   #1566 design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/new-messages-pill-count-title-ui66.js', 'utf8');
const npc = require(
  '../src/ui/components/new-messages-pill-count-title-ui66.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: exact counts past the cap, malformed no title
assert.strictEqual(npc.newMessagesPillCountTitle(1),
  'Unseen messages: 1');
assert.strictEqual(npc.newMessagesPillCountTitle(99),
  'Unseen messages: 99');
assert.strictEqual(npc.newMessagesPillCountTitle(100),
  'Unseen messages: 100');
assert.strictEqual(npc.newMessagesPillCountTitle(12345),
  'Unseen messages: 12345');
for (const bad of [0, -1, 1.5, '3', NaN, null, undefined, Infinity]) {
  assert.strictEqual(npc.newMessagesPillCountTitle(bad), '',
    'bad count must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'new-messages-pill-count-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// count span title, visible count text intact
assert(page.includes(
  "function npcTitle(n){return Number.isInteger(n)&&n>0" +
  "?'Unseen messages: '+n:''}"),
  'PAGE npcTitle must mirror the module');
assert(page.includes(
  '<span class="tc-new-messages-pill__count" title="' +
  "'+esc(npcTitle(unseenNew))+'\">'+c+'</span>"),
  'count span must carry npcTitle title beside its text');
assert(!page.includes('.tc-new-messages-pill-count-title'),
  'new visible pill-count-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-new-messages-pill-count-title-ui66-ok');
