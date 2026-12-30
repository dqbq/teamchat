'use strict';
/* PAGE room-list-items-title
   wiring guard (ui-82):
   src/ui/components/room-
   list-items-title-ui82.js
   wired into PAGE. ui-77
   titled the room list head
   and ui-28 its count span,
   but the tc-room-list__items
   wrapper itself carried
   none, so hover in the gaps
   between room rows never
   spelled out the items
   together. PAGE now puts
   the label only in the
   items title; visible text,
   CSS and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/room-list-items-title-ui82.js', 'utf8');
const rli = require(
  '../src/ui/components/room-list-items-title-ui82.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: heading+count labelled, trimmed, malformed no title
assert.strictEqual(rli.roomListItemsTitle('Rooms', 2),
  'Room list items: Rooms (2 rooms)');
assert.strictEqual(rli.roomListItemsTitle('Rooms', 1),
  'Room list items: Rooms (1 room)');
assert.strictEqual(rli.roomListItemsTitle('  Rooms  ', 0),
  'Room list items: Rooms (0 rooms)');
assert.strictEqual(rli.roomListItemsTitle('Rooms', -1),
  'Room list items: Rooms');
assert.strictEqual(rli.roomListItemsTitle('Rooms', 1.5),
  'Room list items: Rooms');
assert.strictEqual(rli.roomListItemsTitle('Rooms', '2'),
  'Room list items: Rooms');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(rli.roomListItemsTitle(bad, 2), '',
    'bad heading must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-list-items-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// items title, visible rows/count rendering intact
assert(page.includes(
  "function rliTitle(t,n){return typeof t=='string'&&t.trim()" +
  "?'Room list items: '+t.trim()+((typeof n=='number'&&isFinite(n)" +
  "&&Math.floor(n)==n&&n>=0)?' ('+n+(n==1?' room':' rooms')+')':''):''}"),
  'PAGE rliTitle must mirror the module');
assert(page.includes(
  "<div id=rooms class=tc-room-list__items " +
  "title='Room list items: Rooms'>"),
  'items wrapper must carry initial rliTitle title');
assert(page.includes(
  "rooms.title=rliTitle('Rooms',ls.length);"),
  'loadRooms must refresh items title with the count');
assert(!page.includes('.tc-room-list-items-title'),
  'new visible room-list-items-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-list-items-title-ui82-ok');
