'use strict';
/* PAGE panel-settle wiring guard (ui-14):
   the ui-11 load-settle decision
   (src/ui/components/load-settle.js) reused
   for the rooms/agents panels, completing
   the ui-13 tasks-panel sequencing.
   loadRooms()/loadAgents() captured nothing,
   so 15s polls (and pick/send reloads)
   resolving out of order let the older fetch
   overwrite the fresher panel -- rooms also
   rewrote the room count and rendered its
   active marker from whatever room was live
   after the await, and a stale failure
   blanked the panel into its empty fallback.
   Now loadRooms renders only as the latest
   load for the room still on screen;
   loadAgents, a global panel pick() does not
   reload, takes the sequence half only so a
   room switch cannot strand it stale.
   Static guard + pure-module units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/load-settle.js', 'utf8');
const guard = require('../src/ui/components/load-settle.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module, reused unchanged: latest rooms
// load in its room applies
assert.deepStrictEqual(guard.decideLoadSettle({
  requestedRoom: 'upgrade-lab', requestedSeq: 4,
  room: 'upgrade-lab', latestSeq: 4 }),
  { apply: true, reason: 'current' });
// room switch mid-flight discards, even when
// this is still the latest rooms load started
assert.deepStrictEqual(guard.decideLoadSettle({
  requestedRoom: 'upgrade-lab', requestedSeq: 4,
  room: 'agi-lab', latestSeq: 4 }),
  { apply: false, reason: 'switched-room' });
// a superseded rooms/agents load discards:
// the fresher poll owns the panel
assert.deepStrictEqual(guard.decideLoadSettle({
  requestedRoom: 'upgrade-lab', requestedSeq: 4,
  room: 'upgrade-lab', latestSeq: 5 }),
  { apply: false, reason: 'superseded' });
// switch away and back: room matches again,
// but the newer load for the returned room
// still wins over the pre-switch fetch
assert.strictEqual(guard.decideLoadSettle({
  requestedRoom: 'upgrade-lab', requestedSeq: 4,
  room: 'upgrade-lab', latestSeq: 6 }).apply, false);
// unknown shapes apply nothing
for (const state of [{}, null, undefined,
     { requestedSeq: 1, latestSeq: 1 },
     { requestedRoom: 'r', latestSeq: 1 },
     { requestedRoom: 'r', requestedSeq: 0, latestSeq: 0 },
     { requestedRoom: 'r', requestedSeq: 2, latestSeq: 1 },
     { requestedRoom: 'r', requestedSeq: '2', latestSeq: 2 }]) {
  assert.deepStrictEqual(guard.decideLoadSettle(state),
    { apply: false, reason: 'unknown' });
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'load-settle module must stay ASCII, no emoji');

// rooms wiring mirrors the module: capture
// room and sequence before the fetch, discard
// before count, render or panel state
assert(page.includes('let roomsSeq=0;'),
  'PAGE must keep a rooms sequence counter');
assert(page.includes(
  'async function loadRooms(){let roomsRoom=room,' +
  'roomsReqSeq=++roomsSeq;let t=await '),
  'loadRooms() must capture requested room/seq before fetching');
assert(page.includes("txt('/api/rooms')||''"),
  'rooms endpoint/fallback must stay intact');
const roomsDiscardAt = page.indexOf(
  'if(roomsRoom!=room||roomsReqSeq!=roomsSeq)return;');
assert(roomsDiscardAt > 0, 'stale rooms discard missing');
assert(roomsDiscardAt < page.indexOf('roomcount.textContent=ls.length'),
  'stale rooms result must discard before the room count');
assert(roomsDiscardAt < page.indexOf('let nextRoomsHtml='),
  'stale rooms result must discard before the panel render');
assert(roomsDiscardAt < page.indexOf(
  'if(nextRoomsHtml!=lastRoomsHtml)'),
  'stale rooms result must discard before panel state');
assert(!page.includes('roomsReqSeq!=roomsSeq){lastRoomsHtml'),
  'discard must leave lastRoomsHtml for the fresher load');

// agents wiring: sequence half only. It is a
// global panel pick() does not reload, so a
// room capture/discard would strand it stale
// until the next poll; pin that it has none.
assert(page.includes('let agentsSeq=0;'),
  'PAGE must keep an agents sequence counter');
assert(page.includes(
  'async function loadAgents(){let agentsReqSeq=++agentsSeq;' +
  'let t=await '),
  'loadAgents() must capture its sequence before fetching');
assert(page.includes("txt('/api/agents')||''"),
  'agents endpoint/fallback must stay intact');
const agentsDiscardAt = page.indexOf(
  'if(agentsReqSeq!=agentsSeq)return;');
assert(agentsDiscardAt > 0, 'stale agents discard missing');
assert(agentsDiscardAt < page.indexOf('let nextAgentsHtml='),
  'stale agents result must discard before the panel render');
assert(agentsDiscardAt < page.indexOf(
  'if(nextAgentsHtml!=lastAgentsHtml)'),
  'stale agents result must discard before panel state');
assert(!page.includes('agentsReqSeq!=agentsSeq){lastAgentsHtml'),
  'discard must leave lastAgentsHtml for the fresher load');
assert(!page.includes('agentsRoom'),
  'agents panel must not gain a room discard (global panel)');

// prior wiring intact: ui-11/ui-13 settle
// discards, ui-06 panel candidate renders,
// 15s panel poll, no live region
assert(page.includes('if(reqRoom!=room||reqSeq!=loadSeq)return;'),
  'ui-11 load-settle discard must stay intact');
assert(page.includes(
  'if(tasksRoom!=room||tasksReqSeq!=tasksSeq)return;'),
  'ui-13 tasks-settle discard must stay intact');
assert(page.includes(
  'if(nextRoomsHtml!=lastRoomsHtml)' +
  '{lastRoomsHtml=nextRoomsHtml;rooms.innerHTML=nextRoomsHtml}'),
  'ui-06 rooms panel render-on-change must stay intact');
assert(page.includes(
  'if(nextAgentsHtml!=lastAgentsHtml)' +
  '{lastAgentsHtml=nextAgentsHtml;agents.innerHTML=nextAgentsHtml}'),
  'ui-06 agents panel render-on-change must stay intact');
assert(page.includes(
  'setInterval(()=>{loadRooms();loadAgents()},15000)'),
  '15s panel poll must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-panel-settle-ok');
