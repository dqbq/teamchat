'use strict';
/* PAGE composer-draft wiring guard (ui-07):
   src/ui/components/composer-draft.js wired into PAGE
   pick(). pick() used to switch rooms leaving
   body.value and replyTo untouched, so a half-typed
   draft (and a reply id from the old room) silently
   carried into the new room and could be sent to the
   wrong place. Now each room keeps its own in-memory
   draft: leaving saves, entering restores or empties,
   a real switch clears the reply target, and a
   successful send deletes the saved entry so sent
   text cannot resurrect on return. Same-room pick is
   a no-op for draft and reply. Memory-only: nothing
   is persisted across a reload. Polling, markup,
   escaping and aria untouched.
   Static guard + pure-module units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/composer-draft.js', 'utf8');
const draft = require('../src/ui/components/composer-draft.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: leaving saves, entering restores or empties
let r = draft.swapDraft({ drafts: {}, fromRoom: 'agi-lab',
  toRoom: 'upgrade-lab', current: 'half typed' });
assert.strictEqual(r.changed, true);
assert.strictEqual(r.value, '', 'new room starts empty, no carry-over');
assert.strictEqual(r.drafts['agi-lab'], 'half typed');
r = draft.swapDraft({ drafts: r.drafts, fromRoom: 'upgrade-lab',
  toRoom: 'agi-lab', current: 'other text' });
assert.strictEqual(r.value, 'half typed', 'returning restores the draft');
assert.strictEqual(r.drafts['upgrade-lab'], 'other text');
// empty current deletes the entry; whitespace is kept verbatim
r = draft.swapDraft({ drafts: { a: 'old' }, fromRoom: 'a',
  toRoom: 'b', current: '' });
assert.strictEqual('a' in r.drafts, false, 'empty draft must not linger');
r = draft.swapDraft({ drafts: {}, fromRoom: 'a', toRoom: 'b',
  current: '  ' });
assert.strictEqual(r.drafts.a, '  ', 'whitespace draft kept verbatim');
// same-room and invalid switches keep the current text
for (const opts of [
  { drafts: {}, fromRoom: 'a', toRoom: 'a', current: 'keep me' },
  { drafts: {}, fromRoom: '', toRoom: 'b', current: 'keep me' },
  { drafts: {}, fromRoom: 'a', toRoom: null, current: 'keep me' },
  { drafts: null, fromRoom: 'a', toRoom: 'b', current: 7 },
]) {
  const s = draft.swapDraft(opts);
  assert.strictEqual(s.changed, opts.current === 7,
    'only a real switch reports changed');
  assert.strictEqual(s.value,
    typeof opts.current === 'string' ? opts.current : '');
}
// a room named __proto__ is an ordinary key, no pollution
r = draft.swapDraft({ drafts: {}, fromRoom: '__proto__',
  toRoom: 'b', current: 'safe' });
assert.strictEqual(r.drafts['__proto__'], 'safe');
assert.strictEqual({}.polluted, undefined);
r = draft.swapDraft({ drafts: r.drafts, fromRoom: 'b',
  toRoom: '__proto__', current: '' });
assert.strictEqual(r.value, 'safe', '__proto__ draft must restore');
// non-string saved entries are dropped, input map untouched
const input = { a: 7, b: 'kept' };
r = draft.swapDraft({ drafts: input, fromRoom: 'c', toRoom: 'b',
  current: '' });
assert.strictEqual(r.value, 'kept');
assert.strictEqual('a' in r.drafts, false);
assert.deepStrictEqual(input, { a: 7, b: 'kept' },
  'swapDraft must not mutate its input');
assert(!/[^\x00-\x7F]/.test(renderer),
  'composer-draft module must stay ASCII, no emoji');

// PAGE wiring mirrors the module over real state
assert(page.includes('let drafts=Object.create(null);'),
  'PAGE must keep per-room drafts in a null-prototype map');
assert(page.includes(
  'function pick(n){if(n!=room){if(body.value)' +
  'drafts[room]=body.value;else delete drafts[room];room=n;' +
  "body.value=drafts[room]||'';clearReply();unseenNew=0}" +
  'title.textContent=n;title.title=rhTitle(n);' +
  'renderPill();load();' +
  'loadRooms();loadTasks();updateCount()}'),
  'pick() must save/restore the per-room draft and clear reply');
assert(!page.includes('function pick(n){room=n;'),
  'old carry-over pick() must be gone');
assert(page.includes(
  'if(room==sentRoom||drafts[sentRoom]==sentBody)' +
  'delete drafts[sentRoom];' +
  "if(room==sentRoom&&body.value==sentBody)body.value='';" +
  'if(room==sentRoom&&replyTo==sentReply)clearReply();' +
  'else updateCount();if(room==sentRoom){forceScroll=1;body.focus()}' +
  'load();loadTasks();loadRooms()}'),
  'successful send must delete the sent draft entry only (ui-10)');
// memory-only: no persistence sneaks in with the draft
assert(!page.includes('localStorage') &&
       !page.includes('sessionStorage'),
  'drafts must stay in memory, never persisted');

// prior wiring intact: room buttons, reply, send, polling
assert(page.includes('onclick="pick(this.dataset.n)"'),
  'room button pick wiring changed');
assert(page.includes(
  "function clearReply(){replyTo=0;replybar.innerHTML='';" +
  'updateCount()}'),
  'clearReply must stay the reply-reset path');
assert(page.includes('reply_to:replyTo'),
  'send must still post reply_to');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact');
assert(page.includes('setInterval(()=>{loadRooms();loadAgents()},15000)'),
  '15s poll must stay intact');
assert(page.includes('let lastRoomsHtml=null'),
  'ui-06 panel-refresh cache must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-composer-draft-ok');
