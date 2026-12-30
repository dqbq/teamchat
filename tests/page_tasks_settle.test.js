'use strict';
/* PAGE tasks-settle wiring guard (ui-13):
   the ui-11 load-settle decision
   (src/ui/components/load-settle.js) reused
   for the tasks panel. loadTasks() captured
   nothing, so a slow fetch for the old room
   painted its tasks under the new room --
   order cards even labelled with the room
   read after the await -- a stale failure
   blanked the new room's panel into its
   empty fallback, and same-room polls
   resolving out of order let the older one
   overwrite the fresher panel. Now only the
   latest tasks load for the room still on
   screen renders. Static guard + pure-module
   units; CI judge, no local build. */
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

// pure module, reused unchanged: latest tasks
// load in its room applies
assert.deepStrictEqual(guard.decideLoadSettle({
  requestedRoom: 'upgrade-lab', requestedSeq: 7,
  room: 'upgrade-lab', latestSeq: 7 }),
  { apply: true, reason: 'current' });
// room switch mid-flight discards, even when
// this is still the latest tasks load started
assert.deepStrictEqual(guard.decideLoadSettle({
  requestedRoom: 'upgrade-lab', requestedSeq: 7,
  room: 'agi-lab', latestSeq: 7 }),
  { apply: false, reason: 'switched-room' });
// a superseded same-room tasks load discards:
// the fresher poll owns the panel
assert.deepStrictEqual(guard.decideLoadSettle({
  requestedRoom: 'upgrade-lab', requestedSeq: 7,
  room: 'upgrade-lab', latestSeq: 8 }),
  { apply: false, reason: 'superseded' });
// switch away and back: room matches again, but
// the newer load for the returned room wins
assert.strictEqual(guard.decideLoadSettle({
  requestedRoom: 'upgrade-lab', requestedSeq: 7,
  room: 'upgrade-lab', latestSeq: 9 }).apply, false);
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
// panel state on either outcome
assert(page.includes('let tasksSeq=0;'),
  'PAGE must keep a tasks sequence counter');
assert(page.includes(
  'async function loadTasks(){let tasksRoom=room,' +
  'tasksReqSeq=++tasksSeq;let t=await '),
  'loadTasks() must capture requested room/seq before fetching');
assert(page.includes(
  "txt('/api/tasks?room='+encodeURIComponent(tasksRoom))||''"),
  'tasks must be fetched for the captured room, fallback kept');
const discardAt = page.indexOf(
  'if(tasksRoom!=room||tasksReqSeq!=tasksSeq)return;');
assert(discardAt > 0, 'stale tasks discard missing');
assert(discardAt < page.indexOf('let nextTasksHtml=(sec('),
  'stale tasks result must discard before the panel render');
assert(discardAt < page.indexOf(
  'if(nextTasksHtml!=lastTasksHtml)'),
  'stale tasks result must discard before panel state');
// discard is a bare return: it must not touch
// the panel cache the fresher load still needs
assert(!page.includes('tasksReqSeq!=tasksSeq){lastTasksHtml'),
  'discard must leave lastTasksHtml for the fresher load');
// order cards are labelled with the room the
// tasks were fetched for, never the live room
assert(page.includes(
  'tc-order-card__room" title="' +
  "'+esc(orTitle(tasksRoom))+'\">'+esc(tasksRoom)+'"),
  'order card room label must use the captured room');
assert(!page.includes(
  'tc-order-card__room" title="' +
  "'+esc(orTitle(room))+'\">'+esc(room)+'"),
  'order card room label must not read the live room');

// prior wiring intact: ui-11 message load-settle,
// ui-06 panel candidate render, ui-12 visibility
// refresh, polling, no live region
assert(page.includes('if(reqRoom!=room||reqSeq!=loadSeq)return;'),
  'ui-11 load-settle discard must stay intact');
assert(page.includes(
  'if(nextTasksHtml!=lastTasksHtml)' +
  '{lastTasksHtml=nextTasksHtml;tasks.innerHTML=nextTasksHtml}'),
  'ui-06 tasks panel render-on-change must stay intact');
assert(page.includes(
  '()=>{if(!document.hidden){load();loadTasks();updateTitle()}});'),
  'ui-12 visibility refresh must stay intact');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-tasks-settle-ok');
