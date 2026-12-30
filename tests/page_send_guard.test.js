'use strict';
/* PAGE send-guard wiring guard (ui-08):
   src/ui/components/send-guard.js wired into PAGE
   send(). send() had no in-flight state, so Enter
   plus a click (or a double Enter) while the POST
   was still travelling sent the same text twice.
   Now the first send claims the composer: a second
   start returns at once, Send is disabled with
   aria-busy while sending (updateCount owns the
   button state, so typing mid-send cannot re-enable
   it), and success, HTTP failure and network
   failure each release the claim before returning,
   so kept text stays retryable (ui-03). Static
   markup still carries no aria-busy: the busy state
   exists only while a real send is in flight.
   Static guard + pure-module units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/send-guard.js', 'utf8');
const guard = require('../src/ui/components/send-guard.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: only an idle, non-empty, in-cap
// composer may start a send
assert.deepStrictEqual(
  guard.decideSendStart({ sending: false, value: 'hi', over: false }),
  { start: true, reason: '' });
assert.deepStrictEqual(
  guard.decideSendStart({ sending: true, value: 'hi', over: false }),
  { start: false, reason: 'sending' },
  'a second start while in flight must be refused');
assert.deepStrictEqual(
  guard.decideSendStart({ sending: false, value: '', over: false }),
  { start: false, reason: 'empty' });
assert.deepStrictEqual(
  guard.decideSendStart({ sending: false, value: 'hi', over: true }),
  { start: false, reason: 'over' });
// in-flight wins over every other refusal; unknown
// state never starts; whitespace stays sendable
assert.strictEqual(
  guard.decideSendStart({ sending: 1, value: '', over: true }).reason,
  'sending');
for (const opts of [{}, { value: 7 }, null, undefined]) {
  assert.strictEqual(guard.decideSendStart(opts).start, false,
    'unknown composer state must not start a send');
}
assert.strictEqual(
  guard.decideSendStart({ value: '  ' }).start, true,
  'whitespace draft behaviour must not change here');
// button state: disabled while sending or over,
// aria-busy only while actually sending
assert.deepStrictEqual(guard.sendButtonState({}),
  { disabled: false, ariaBusy: false });
assert.deepStrictEqual(guard.sendButtonState({ sending: true }),
  { disabled: true, ariaBusy: true });
assert.deepStrictEqual(guard.sendButtonState({ over: true }),
  { disabled: true, ariaBusy: false });
assert(!/[^\x00-\x7F]/.test(renderer),
  'send-guard module must stay ASCII, no emoji');

// PAGE wiring mirrors the module over real state
assert(page.includes('let sending=0;'),
  'PAGE must keep the in-flight send claim');
assert(page.includes(
  'async function send(){if(sending)return;' +
  'if(!body.value||!updateCount())return;sending=1;' +
  'let sentRoom=room,sentBody=body.value,sentReply=replyTo;' +
  "updateCount();senderror.textContent='';let r;try{" +
  "r=await fetch('/api/post',"),
  'send() must claim the composer before the fetch');
assert(page.includes(
  "let btn=document.querySelector('.tc-composer-send');" +
  "let state=sending?'sending':over?'over':body.value?'ready':'empty';" +
  "document.querySelector('.tc-composer').dataset.state=state;" +
  "btn.disabled=state!='ready';" +
  "if(sending)btn.setAttribute('aria-busy','true');" +
  "else btn.removeAttribute('aria-busy');return !over}"),
  'updateCount must own disabled + aria-busy from sending');
// every outcome releases the claim before returning,
// so a failed send keeps its text retryable (ui-03)
assert(page.includes(
  "senderror.textContent='Not sent - connection failed. " +
  "Your text is kept; try again.';sending=0;updateCount();" +
  'body.focus();return}'),
  'network failure must release the send claim');
assert(page.includes(
  "if(!r.ok){senderror.textContent='Not sent ('+r.status+'). " +
  "Your text is kept; try again.';sending=0;updateCount();" +
  'body.focus();return}'),
  'HTTP failure must release the send claim');
assert(page.includes(
  'sending=0;if(room==sentRoom||drafts[sentRoom]==sentBody)' +
  'delete drafts[sentRoom];' +
  "if(room==sentRoom&&body.value==sentBody)body.value='';" +
  'if(room==sentRoom&&replyTo==sentReply)clearReply();' +
  'else updateCount();if(room==sentRoom){forceScroll=1;body.focus()}' +
  'load();loadTasks();loadRooms()}'),
  'success must release the claim and settle sent text only (ui-10)');
// the claim is set once and released on exactly the
// three outcome paths, never left stuck on
assert.strictEqual(page.split('sending=1;').length - 1, 1,
  'send claim must be taken in exactly one place');
assert.strictEqual(page.split('sending=0;').length - 1, 4,
  'send claim: one declaration + release on all outcomes');
// static markup never fakes the busy state
assert(!page.includes('tc-composer-send" aria-busy') &&
       !page.includes("tc-composer-send' aria-busy"),
  'aria-busy must come from a real in-flight send only');

// prior wiring intact: Enter, failure words, draft,
// polling, no live region on the wholesale log
assert(page.includes(
  "body.addEventListener('keydown',e=>{if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()})"),
  'Enter-to-send behaviour changed');
assert(page.includes('body:payloadText()}'),
  'send() must post the payload the count measured');
assert(page.includes('let drafts=Object.create(null);'),
  'ui-07 per-room draft map must stay intact');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-send-guard-ok');
