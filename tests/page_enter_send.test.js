'use strict';
/* PAGE enter-send wiring guard (ui-09):
   src/ui/components/enter-send.js wired into PAGE
   composer keydown. Enter-to-send had no IME
   guard, so Enter confirming an IME candidate
   (e.g. Bangla typing) sent the half-composed
   message; the global shortcuts already refused
   composition, the composer did not. Now Enter
   sends only outside composition, legacy keyCode
   229 never sends, and every other key is
   untouched. Static guard + pure-module units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/enter-send.js', 'utf8');
const guard = require('../src/ui/components/enter-send.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: plain Enter sends, composing Enter
// and legacy 229 never do, other keys never send
assert.deepStrictEqual(guard.decideEnterSend({ key: 'Enter' }),
  { send: true, reason: '' });
assert.deepStrictEqual(
  guard.decideEnterSend({ key: 'Enter', isComposing: true }),
  { send: false, reason: 'composing' },
  'Enter confirming an IME candidate must not send');
assert.deepStrictEqual(
  guard.decideEnterSend({ key: 'Enter', keyCode: 229 }),
  { send: false, reason: 'composing' },
  'legacy IME-processing keyCode 229 must not send');
assert.deepStrictEqual(guard.decideEnterSend({ key: 'a' }),
  { send: false, reason: 'not-enter' });
assert.deepStrictEqual(guard.decideEnterSend({ key: 'Escape' }),
  { send: false, reason: 'not-enter' });
// composition wins over the key check; unknown
// shapes never send; a real Enter keyCode is fine
assert.strictEqual(
  guard.decideEnterSend({ key: 'a', isComposing: true }).reason,
  'composing');
for (const evt of [{}, null, undefined, { key: 13 }]) {
  assert.strictEqual(guard.decideEnterSend(evt).send, false,
    'unknown keydown shape must not send');
}
assert.strictEqual(
  guard.decideEnterSend({ key: 'Enter', keyCode: 13 }).send, true);
assert(!/[^\x00-\x7F]/.test(renderer),
  'enter-send module must stay ASCII, no emoji');

// PAGE wiring mirrors the module on the composer
assert(page.includes(
  "body.addEventListener('keydown',e=>{" +
  "if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()});"),
  'composer Enter must be IME-guarded before send()');
assert.strictEqual(
  page.split("body.addEventListener('keydown'").length - 1, 1,
  'exactly one composer keydown handler');
// the unguarded form is gone everywhere
assert(!page.includes("if(e.key=='Enter')send()"),
  'unguarded Enter-to-send must not remain');

// prior wiring intact: ui-08 send claim, global
// shortcuts IME guard, draft, polling, no live region
assert(page.includes('let sending=0;'),
  'ui-08 in-flight send claim must stay intact');
assert(page.includes(
  'if(e.isComposing||e.ctrlKey||e.metaKey||e.altKey)return;'),
  'global shortcut IME guard must stay intact');
assert(page.includes('let drafts=Object.create(null);'),
  'per-room draft map must stay intact');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-enter-send-ok');
