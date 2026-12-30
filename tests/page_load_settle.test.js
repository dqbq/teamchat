'use strict';
/* PAGE load-settle wiring guard (ui-11):
   src/ui/components/load-settle.js wired into
   PAGE load(). load() captured nothing, so a
   room switch mid-flight painted the old
   room's messages into the new room and set
   logRoom/pillRoom/seenMaxId/msgMap from
   old-room data; a stale failure painted over
   the new skeleton, and same-room loads
   resolving out of order let the older poll
   overwrite the fresher render. Now only the
   latest load for the room still on screen
   settles. Static guard + pure-module units;
   CI judge, no local build. */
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

// pure module: latest load in its room applies
assert.deepStrictEqual(guard.decideLoadSettle({
  requestedRoom: 'agi-lab', requestedSeq: 3,
  room: 'agi-lab', latestSeq: 3 }),
  { apply: true, reason: 'current' });
// room switch mid-flight discards, even when
// this is still the latest load started
assert.deepStrictEqual(guard.decideLoadSettle({
  requestedRoom: 'agi-lab', requestedSeq: 3,
  room: 'upgrade-lab', latestSeq: 3 }),
  { apply: false, reason: 'switched-room' });
// a superseded same-room load discards: the
// fresher load owns the log and the pill state
assert.deepStrictEqual(guard.decideLoadSettle({
  requestedRoom: 'agi-lab', requestedSeq: 3,
  room: 'agi-lab', latestSeq: 4 }),
  { apply: false, reason: 'superseded' });
// switched and superseded reports the switch
assert.strictEqual(guard.decideLoadSettle({
  requestedRoom: 'agi-lab', requestedSeq: 3,
  room: 'upgrade-lab', latestSeq: 4 }).reason,
  'switched-room');
// switch away and back: room matches again, but
// the newer load for the returned room wins
assert.strictEqual(guard.decideLoadSettle({
  requestedRoom: 'agi-lab', requestedSeq: 3,
  room: 'agi-lab', latestSeq: 5 }).apply, false);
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

// PAGE wiring mirrors the module: capture room
// and sequence before the fetch, fetch the
// captured room, discard before any render or
// state mutation on either outcome
assert(page.includes('let loadSeq=0;'),
  'PAGE must keep a load sequence counter');
assert(page.includes(
  'async function load(){let reqRoom=room,reqSeq=++loadSeq;' +
  'let near=forceScroll||'),
  'load() must capture requested room/seq before fetching');
assert(page.includes(
  "txt('/api/messages?room='+encodeURIComponent(reqRoom))"),
  'messages must be fetched for the captured room');
assert(page.includes(
  "txt('/api/message-times?room='+encodeURIComponent(reqRoom))"),
  'message-times must be fetched for the captured room');
const discardAt = page.indexOf(
  'if(reqRoom!=room||reqSeq!=loadSeq)return;');
assert(discardAt > 0, 'stale load discard missing');
assert(discardAt < page.indexOf('if(t===null){'),
  'stale failure must discard before the error render');
assert(discardAt < page.indexOf('let sameRoom=pillRoom==room;'),
  'stale success must discard before pill/log state');
assert(discardAt < page.indexOf('pillRoom=room;logRoom=room;'),
  'stale success must not record its room as shown');
// discard is a bare return: it must not clear
// forceScroll the superseding load still needs
assert(!page.includes('reqSeq!=loadSeq){forceScroll=0'),
  'discard must leave forceScroll for the fresher load');

// prior wiring intact: ui-05 log cache, skeleton
// hook, ui-10 send-settle, polling, no live region
assert(page.includes('let lastLogHtml=null;'),
  'ui-05 rendered-log cache must stay intact');
assert(page.includes(
  "if(logRoom!=room&&!log.querySelector('[data-state=loading]')&&" +
  "!log.querySelector('[data-state=error]'))" +
  '{msgMap={};log.innerHTML=skeletonHtml()}'),
  'skeleton hook must stay intact');
assert(page.includes(
  'if(room==sentRoom&&body.value==sentBody)body.value=\'\';'),
  'ui-10 send-settle must stay intact');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-load-settle-ok');
