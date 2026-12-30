'use strict';
/* PAGE room-list-section-
   title wiring guard
   (ui-84): src/ui/components/
   room-list-section-title-
   ui84.js wired into PAGE.
   ui-77 titled the room
   list head, ui-83 its
   Rooms h3, ui-28 its
   count span and ui-82 its
   items wrapper, but the
   tc-room-list section
   itself carried none, so
   hover on the card never
   spelled it out with the
   count. PAGE now puts the
   label only in the section
   title; visible text, CSS
   and layout unchanged
   (owner #1566 design
   gate). Static guard +
   pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/room-list-section-title-ui84.js', 'utf8');
const rls = require(
  '../src/ui/components/room-list-section-title-ui84.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: heading+count labelled, trimmed, malformed no title
assert.strictEqual(rls.roomListSectionTitle('Rooms', 2),
  'Room list section: Rooms (2 rooms)');
assert.strictEqual(rls.roomListSectionTitle('Rooms', 1),
  'Room list section: Rooms (1 room)');
assert.strictEqual(rls.roomListSectionTitle('  Rooms  ', 0),
  'Room list section: Rooms (0 rooms)');
assert.strictEqual(rls.roomListSectionTitle('Rooms', -1),
  'Room list section: Rooms');
assert.strictEqual(rls.roomListSectionTitle('Rooms', 1.5),
  'Room list section: Rooms');
assert.strictEqual(rls.roomListSectionTitle('Rooms', '2'),
  'Room list section: Rooms');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(rls.roomListSectionTitle(bad, 2), '',
    'bad heading must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-list-section-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// section title, visible rows/count rendering intact
assert(page.includes(
  "function rlsTitle(t,n){return typeof t=='string'&&t.trim()" +
  "?'Room list section: '+t.trim()+((typeof n=='number'&&isFinite(n)" +
  "&&Math.floor(n)==n&&n>=0)?' ('+n+(n==1?' room':' rooms')+')':''):''}"),
  'PAGE rlsTitle must mirror the module');
assert(page.includes(
  "<section class='card tc-room-list' tabindex=0 " +
  "aria-label='Rooms' title='Room list section: Rooms'>"),
  'section must carry initial rlsTitle title');
assert(page.includes(
  "document.querySelector('.tc-room-list').title=" +
  "rlsTitle('Rooms',ls.length);"),
  'loadRooms must refresh section title with the count');
assert(!page.includes('.tc-room-list-section'),
  'new visible room-list-section styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-list-section-title-ui84-ok');
