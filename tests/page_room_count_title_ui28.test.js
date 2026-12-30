'use strict';
/* PAGE room-count-title wiring guard
   (ui-28): src/ui/components/
   room-count-title-ui28.js wired
   into PAGE. ui-27 gave the room
   header heading its full name on
   hover, but the Rooms head count
   is a bare number with a static
   "Room count" aria-label and a
   hover showed nothing. PAGE now
   puts the full label only in the
   count span title ("1 room" /
   "N rooms"); the visible number,
   CSS and layout are unchanged
   (owner #1566 design gate).
   Static guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/room-count-title-ui28.js', 'utf8');
const rc = require(
  '../src/ui/components/room-count-title-ui28.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: singular/plural exact, never faked
assert.strictEqual(rc.roomCountTitle(0), '0 rooms');
assert.strictEqual(rc.roomCountTitle(1), '1 room');
assert.strictEqual(rc.roomCountTitle(2), '2 rooms');
assert.strictEqual(rc.roomCountTitle(12345), '12345 rooms');
for (const bad of [-1, 1.5, '2', '', null, undefined, NaN, {}]) {
  assert.strictEqual(rc.roomCountTitle(bad), '',
    'bad count must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-count-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// count span title, visible number unchanged
assert(page.includes(
  "function rcTitle(n){return n==1?'1 room':n+' rooms'}"),
  'PAGE rcTitle must mirror the module');
assert(page.includes(
  '<span class=tc-room-list__count id=roomcount ' +
  "aria-label='Room count' title='0 rooms'>0</span>"),
  'count span must carry title, visible 0 unchanged');
assert(page.includes(
  'roomcount.textContent=ls.length;' +
  'roomcount.title=rcTitle(ls.length);'),
  'loadRooms() must update count title with the rooms');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-room-count-title'),
  'new visible room-count-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-count-title-ui28-ok');
