'use strict';
/* PAGE room-pick wiring guard (ui-15):
   src/ui/components/room-pick.js wired into
   PAGE pick(). pick() cleared unseenNew on
   every pick, so clicking the room already
   on screen while scrolled up erased the
   new-messages pill and the ui-01 title badge
   although nothing was read, and the reload
   could not restore the count (seenMaxId
   already covers those messages, fresh is 0).
   Only a real switch clears unseen now; a
   same-room pick is a refresh and preserves
   it. Static guard plus pure-module units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/room-pick.js', 'utf8');
const guard = require('../src/ui/components/room-pick.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// real switch: clears, so the old room's count
// cannot badge the new room
assert.deepStrictEqual(guard.decideRoomPick({
  currentRoom: 'upgrade-lab', pickedRoom: 'agi-lab', unseen: 7 }),
  { switched: true, unseen: 0, reason: 'switch' });
// same room again: refresh only, count preserved
// exactly -- the ui-15 gap itself
assert.deepStrictEqual(guard.decideRoomPick({
  currentRoom: 'upgrade-lab', pickedRoom: 'upgrade-lab', unseen: 7 }),
  { switched: false, unseen: 7, reason: 'same-room' });
// same room with nothing unseen stays zero
assert.deepStrictEqual(guard.decideRoomPick({
  currentRoom: 'upgrade-lab', pickedRoom: 'upgrade-lab', unseen: 0 }),
  { switched: false, unseen: 0, reason: 'same-room' });
// switch with nothing unseen still switches
assert.deepStrictEqual(guard.decideRoomPick({
  currentRoom: 'agi-lab', pickedRoom: 'upgrade-lab', unseen: 0 }),
  { switched: true, unseen: 0, reason: 'switch' });
// unknown shapes switch nothing and never erase
// a provable count
for (const state of [{}, null, undefined,
     { currentRoom: 'r', unseen: 3 },
     { pickedRoom: 'r', unseen: 3 },
     { currentRoom: '', pickedRoom: 'r', unseen: 3 },
     { currentRoom: 'r', pickedRoom: '', unseen: 3 },
     { currentRoom: 'r', pickedRoom: 'x', unseen: -1 },
     { currentRoom: 'r', pickedRoom: 'x', unseen: 1.5 },
     { currentRoom: 'r', pickedRoom: 'x', unseen: '3' }]) {
  const got = guard.decideRoomPick(state);
  assert.strictEqual(got.reason, 'unknown');
  assert.strictEqual(got.switched, false);
}
assert.strictEqual(guard.decideRoomPick(
  { currentRoom: 'r', unseen: 3 }).unseen, 3,
  'unknown shape must not erase the carried count');
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-pick module must stay ASCII, no emoji');

// PAGE wiring mirrors the module: unseenNew=0
// lives inside the real-switch branch, after
// the draft/reply reset, and nowhere in the
// unconditional tail of pick()
assert(page.includes(
  'function pick(n){if(n!=room){if(body.value)' +
  "drafts[room]=body.value;else delete drafts[room];" +
  "room=n;body.value=drafts[room]||'';clearReply();" +
  'unseenNew=0}title.textContent=n;' +
  'title.title=rhTitle(n);renderPill();' +
  'load();loadRooms();loadTasks();updateCount()}'),
  'pick() must clear unseen only on a real switch');
assert(!page.includes('title.textContent=n;unseenNew=0;'),
  'unconditional unseen clear in pick() must be gone');

// prior wiring intact: ui-07 draft map, ui-12
// load settle, pill/title over unseenNew, the
// scroll-to-bottom clear, no live region
assert(page.includes('let drafts=Object.create(null);'),
  'ui-07 draft map must stay intact');
assert(page.includes(
  'else if(ownSend||(near&&!document.hidden))unseenNew=0;'),
  'ui-12 unseen settle must stay intact');
assert(page.includes('function updateTitle(){let t=(unseenNew?'),
  'ui-01 title badge must keep reading unseenNew');
assert(page.includes(
  '{unseenNew=0;renderPill()}});'),
  'scroll-to-bottom must still clear unseen');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-pick-ok');
