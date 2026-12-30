'use strict';
/* PAGE keyboard-shortcuts wiring guard (ui-02):
   src/ui/components/keyboard-shortcuts.js wired into
   PAGE. Replying focuses the composer, but cancelling
   a reply needed the mouse, and getting back to the
   composer after reading meant tabbing past every
   room/agent/task control. Escape now cancels an
   active reply (from the composer or any non-field),
   '/' focuses the composer from non-fields only.
   Adaptations pinned: modifier chords, IME
   composition, key repeat and typing in a field are
   never hijacked; Escape with no reply is a no-op;
   the existing Enter-to-send handler stays
   byte-identical. Static guard + pure-module units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/keyboard-shortcuts.js', 'utf8');
const shortcuts = require('../src/ui/components/keyboard-shortcuts.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: Escape cancels only an active reply
assert.strictEqual(shortcuts.actionFor(
  { key: 'Escape', replyTo: 7, editable: true, inComposer: true }),
  'cancel-reply');
assert.strictEqual(shortcuts.actionFor(
  { key: 'Escape', replyTo: 7 }), 'cancel-reply');
for (const replyTo of [0, -1, 'x', null, undefined, NaN, Infinity]) {
  assert.strictEqual(shortcuts.actionFor({ key: 'Escape', replyTo }),
    null, 'Escape with replyTo ' + replyTo + ' must be a no-op');
}
// Escape in another field (name/token) is left alone
assert.strictEqual(shortcuts.actionFor(
  { key: 'Escape', replyTo: 7, editable: true, inComposer: false }),
  null);
// '/' focuses the composer only from a non-field
assert.strictEqual(shortcuts.actionFor({ key: '/' }), 'focus-composer');
assert.strictEqual(shortcuts.actionFor(
  { key: '/', editable: true, inComposer: true }), null);
assert.strictEqual(shortcuts.actionFor(
  { key: '/', editable: true }), null);
assert.strictEqual(shortcuts.actionFor(
  { key: '/', repeat: true }), null);
// browser chords and IME composition are never hijacked
for (const mod of ['ctrlKey', 'metaKey', 'altKey']) {
  assert.strictEqual(shortcuts.actionFor(
    { key: 'Escape', replyTo: 7, [mod]: true }), null, mod);
  assert.strictEqual(shortcuts.actionFor(
    { key: '/', [mod]: true }), null, mod);
}
assert.strictEqual(shortcuts.actionFor(
  { key: 'Escape', replyTo: 7, composing: true }), null);
assert.strictEqual(shortcuts.actionFor(
  { key: '/', composing: true }), null);
// unrelated keys and empty input do nothing
assert.strictEqual(shortcuts.actionFor({ key: 'Enter', replyTo: 7 }), null);
assert.strictEqual(shortcuts.actionFor({}), null);
assert.strictEqual(shortcuts.actionFor(null), null);
assert(!/[^\x00-\x7F]/.test(renderer),
  'keyboard-shortcuts module must stay ASCII, no emoji');

// PAGE wiring mirrors the module decision over real state
assert(page.includes(
  "document.addEventListener('keydown',e=>{" +
  'if(e.isComposing||e.ctrlKey||e.metaKey||e.altKey)return;' +
  'let t=e.target,tag=t&&t.tagName,' +
  "ed=tag=='INPUT'||tag=='TEXTAREA'||tag=='SELECT'||" +
  '(t&&t.isContentEditable);' +
  "if(e.key=='Escape'&&replyTo&&(!ed||t==body))" +
  '{e.preventDefault();clearReply();body.focus()}' +
  "else if(e.key=='/'&&!ed&&!e.repeat)" +
  '{e.preventDefault();body.focus()}})'),
  'PAGE keydown handler must mirror actionFor over replyTo/body');
// Enter-to-send and composer count hooks untouched
assert(page.includes(
  "body.addEventListener('keydown',e=>{if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()})"),
  'Enter-to-send handler must stay intact');
assert(page.includes("body.addEventListener('input',updateCount)"),
  'composer count input hook must stay intact');
// clearReply itself unchanged: shortcut reuses it, no fork
assert(page.includes(
  "function clearReply(){replyTo=0;replybar.innerHTML='';updateCount()}"),
  'clearReply must stay the single cancel path');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-keyboard-shortcuts-ok');
