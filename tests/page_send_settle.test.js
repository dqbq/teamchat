'use strict';
/* PAGE send-settle wiring guard (ui-10):
   src/ui/components/send-settle.js wired into PAGE
   send() success. Success used to clear the
   composer, the current room draft and the reply
   unconditionally after the await, wiping text
   typed mid-send and, after a mid-send room
   switch, the new room's restored draft/composer.
   Now only what still equals what was sent is
   settled. Static guard + pure-module units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/send-settle.js', 'utf8');
const guard = require('../src/ui/components/send-settle.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: untouched composer settles fully
assert.deepStrictEqual(guard.decideSendSettle({
  sentRoom: 'agi-lab', sentBody: 'hello', sentReply: 7,
  room: 'agi-lab', body: 'hello', draft: 'hello', replyTo: 7 }),
  { clearComposer: true, deleteDraft: true,
    clearReply: true, scroll: true, reason: 'settled' });
// text typed mid-send survives; reply still settles
assert.deepStrictEqual(guard.decideSendSettle({
  sentRoom: 'agi-lab', sentBody: 'hello', sentReply: 7,
  room: 'agi-lab', body: 'hello next', draft: 'old', replyTo: 7 }),
  { clearComposer: false, deleteDraft: true,
    clearReply: true, scroll: true, reason: 'kept-edit' });
// a reply picked mid-send is kept
assert.strictEqual(guard.decideSendSettle({
  sentRoom: 'agi-lab', sentBody: 'hello', sentReply: 0,
  room: 'agi-lab', body: 'hello', replyTo: 9 }).clearReply, false);
// switched room: new room untouched, sent draft
// deleted only while it still equals the sent text
assert.deepStrictEqual(guard.decideSendSettle({
  sentRoom: 'agi-lab', sentBody: 'hello', sentReply: 7,
  room: 'upgrade-lab', body: 'draft here',
  draft: 'hello', replyTo: 3 }),
  { clearComposer: false, deleteDraft: true,
    clearReply: false, scroll: false, reason: 'switched-room' });
assert.strictEqual(guard.decideSendSettle({
  sentRoom: 'agi-lab', sentBody: 'hello', sentReply: 0,
  room: 'upgrade-lab', body: '', draft: 'hello edited',
  replyTo: 0 }).deleteDraft, false,
  'edit saved before leaving must stay as the draft');
// unknown shapes settle nothing
for (const state of [{}, null, undefined,
     { sentBody: 'x' }, { sentRoom: 'r' }]) {
  assert.deepStrictEqual(guard.decideSendSettle(state),
    { clearComposer: false, deleteDraft: false,
      clearReply: false, scroll: false, reason: 'unknown' });
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'send-settle module must stay ASCII, no emoji');

// PAGE wiring mirrors the module: capture at send
// start, settle conditionally on success
assert(page.includes(
  'if(!body.value||!updateCount())return;sending=1;' +
  'let sentRoom=room,sentBody=body.value,sentReply=replyTo;' +
  "updateCount();senderror.textContent='';let r;try{"),
  'send() must capture sent room/body/reply before the fetch');
assert(page.includes(
  'sending=0;' +
  'if(room==sentRoom||drafts[sentRoom]==sentBody)' +
  'delete drafts[sentRoom];' +
  'if(room==sentRoom&&body.value==sentBody)body.value=\'\';' +
  'if(room==sentRoom&&replyTo==sentReply)clearReply();' +
  'else updateCount();' +
  'if(room==sentRoom){forceScroll=1;body.focus()}' +
  'load();loadTasks();loadRooms()}'),
  'success must settle only what still equals what was sent');
// the unconditional clear is gone everywhere
assert(!page.includes("delete drafts[room];body.value='';clearReply();"),
  'unconditional post-send clear must not remain');

// prior wiring intact: ui-08 claim, ui-09 IME guard,
// ui-07 drafts, failure words, polling, no live region
assert(page.includes('let sending=0;'),
  'ui-08 in-flight send claim must stay intact');
assert.strictEqual(page.split('sending=0;').length - 1, 4,
  'send claim: one declaration + release on all outcomes');
assert(page.includes(
  "body.addEventListener('keydown',e=>{" +
  "if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()});"),
  'ui-09 IME-guarded Enter must stay intact');
assert(page.includes('let drafts=Object.create(null);'),
  'ui-07 per-room draft map must stay intact');
assert(page.includes('Your text is kept; try again.'),
  'ui-03 failure words must stay intact');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-send-settle-ok');
