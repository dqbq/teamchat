'use strict';
/* PAGE room-list-head-title
   wiring guard (ui-77):
   src/ui/components/room-
   list-head-title-ui77.js
   wired into PAGE. ui-28
   titled the room count
   span, but the
   tc-room-list__head wrapper
   itself carried none, so
   hover on the heading or
   between those pieces never
   spelled out the room list
   header together. PAGE now
   puts the label only in
   the head title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/room-list-head-title-ui77.js', 'utf8');
const rlh = require(
  '../src/ui/components/room-list-head-title-ui77.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: heading+count labelled, trimmed, malformed no title
assert.strictEqual(rlh.roomListHeadTitle('Rooms', 2),
  'Room list header: Rooms (2 rooms)');
assert.strictEqual(rlh.roomListHeadTitle('Rooms', 1),
  'Room list header: Rooms (1 room)');
assert.strictEqual(rlh.roomListHeadTitle('  Rooms  ', 0),
  'Room list header: Rooms (0 rooms)');
assert.strictEqual(rlh.roomListHeadTitle('Rooms', -1),
  'Room list header: Rooms');
assert.strictEqual(rlh.roomListHeadTitle('Rooms', 1.5),
  'Room list header: Rooms');
assert.strictEqual(rlh.roomListHeadTitle('Rooms', '2'),
  'Room list header: Rooms');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(rlh.roomListHeadTitle(bad, 2), '',
    'bad heading must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-list-head-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// head title, visible heading/count rendering intact
assert(page.includes(
  "function rlhTitle(t,n){return typeof t=='string'&&t.trim()" +
  "?'Room list header: '+t.trim()+((typeof n=='number'" +
  "&&isFinite(n)&&Math.floor(n)==n&&n>=0)" +
  "?' ('+n+(n==1?' room':' rooms')+')':''):''}"),
  'PAGE rlhTitle must mirror the module');
assert(page.includes(
  "<div class=tc-room-list__head title='Room list header: Rooms'>" +
  "<h3 class=tc-room-list__title title='Room list title: Rooms'>Rooms</h3>"),
  'head must carry static rlhTitle label beside its pieces');
assert(page.includes(
  'roomcount.title=rcTitle(ls.length);' +
  "document.querySelector('.tc-room-list__head').title=" +
  "rlhTitle('Rooms',ls.length);"),
  'loadRooms must refresh head title with the room count');
assert(!page.includes('.tc-room-list-head-title'),
  'new visible room-list-head-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-list-head-title-ui77-ok');
