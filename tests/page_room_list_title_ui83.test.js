'use strict';
/* PAGE room-list-title
   wiring guard (ui-83):
   src/ui/components/room-
   list-title-ui83.js wired
   into PAGE. ui-77 titled
   the room list head, ui-28
   its count span and ui-82
   its items wrapper, but
   the tc-room-list__title
   h3 itself carried none,
   so hover on the Rooms
   heading never spelled it
   out with the count. PAGE
   now puts the label only
   in the heading title;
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
  'src/ui/components/room-list-title-ui83.js', 'utf8');
const rlt = require(
  '../src/ui/components/room-list-title-ui83.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: heading+count labelled, trimmed, malformed no title
assert.strictEqual(rlt.roomListTitle('Rooms', 2),
  'Room list title: Rooms (2 rooms)');
assert.strictEqual(rlt.roomListTitle('Rooms', 1),
  'Room list title: Rooms (1 room)');
assert.strictEqual(rlt.roomListTitle('  Rooms  ', 0),
  'Room list title: Rooms (0 rooms)');
assert.strictEqual(rlt.roomListTitle('Rooms', -1),
  'Room list title: Rooms');
assert.strictEqual(rlt.roomListTitle('Rooms', 1.5),
  'Room list title: Rooms');
assert.strictEqual(rlt.roomListTitle('Rooms', '2'),
  'Room list title: Rooms');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(rlt.roomListTitle(bad, 2), '',
    'bad heading must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-list-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// heading title, visible rows/count rendering intact
assert(page.includes(
  "function rltTitle(t,n){return typeof t=='string'&&t.trim()" +
  "?'Room list title: '+t.trim()+((typeof n=='number'&&isFinite(n)" +
  "&&Math.floor(n)==n&&n>=0)?' ('+n+(n==1?' room':' rooms')+')':''):''}"),
  'PAGE rltTitle must mirror the module');
assert(page.includes(
  "<h3 class=tc-room-list__title " +
  "title='Room list title: Rooms'>Rooms</h3>"),
  'title heading must carry initial rltTitle title');
assert(page.includes(
  "document.querySelector('.tc-room-list__title').title=" +
  "rltTitle('Rooms',ls.length);"),
  'loadRooms must refresh heading title with the count');
assert(!page.includes('.tc-room-list-title'),
  'new visible room-list-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-list-title-ui83-ok');
