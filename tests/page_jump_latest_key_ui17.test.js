'use strict';
/* PAGE jump-latest-key wiring guard (ui-17):
   src/ui/components/jump-latest-key-ui17.js wired
   into PAGE. The new-messages pill was the only
   way back to the latest message while scrolled
   up, and it needs the mouse. End now reuses the
   pill's own jumpLatest() path, but only while
   unseen messages wait and focus is outside a
   text field; with none waiting End keeps its
   native scroll meaning. Modifier chords, IME
   composition and repeat are never hijacked, and
   the ui-02 Escape/'/' handler stays untouched.
   Owner 1566 design gate: interaction only, no
   visual spread. Static guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/jump-latest-key-ui17.js', 'utf8');
const jump = require('../src/ui/components/jump-latest-key-ui17.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: End jumps only with unseen waiting
assert.strictEqual(
  jump.actionFor({ key: 'End', unseen: 3 }), 'jump-latest');
for (const unseen of [0, -1, 'x', null, undefined, NaN, Infinity]) {
  assert.strictEqual(jump.actionFor({ key: 'End', unseen }), null,
    'End with unseen ' + unseen + ' must keep native meaning');
}
// in a field End keeps its caret meaning
assert.strictEqual(
  jump.actionFor({ key: 'End', unseen: 3, editable: true }), null);
// chords, composition and repeat are never hijacked
for (const mod of ['ctrlKey', 'metaKey', 'altKey', 'shiftKey']) {
  assert.strictEqual(
    jump.actionFor({ key: 'End', unseen: 3, [mod]: true }), null, mod);
}
assert.strictEqual(
  jump.actionFor({ key: 'End', unseen: 3, composing: true }), null);
assert.strictEqual(
  jump.actionFor({ key: 'End', unseen: 3, repeat: true }), null);
// unrelated keys and empty input do nothing
assert.strictEqual(jump.actionFor({ key: 'Home', unseen: 3 }), null);
assert.strictEqual(jump.actionFor({}), null);
assert.strictEqual(jump.actionFor(null), null);
assert(!/[^\x00-\x7F]/.test(renderer),
  'jump-latest-key module must stay ASCII, no emoji');

// PAGE wiring mirrors the module over real state and
// reuses the pill's jumpLatest(), no forked scroll
assert(page.includes(
  "document.addEventListener('keydown',e=>{" +
  "if(e.key!='End'||e.isComposing||e.ctrlKey||" +
  'e.metaKey||e.altKey||e.shiftKey||e.repeat||' +
  '!unseenNew)return;let t=e.target,tag=t&&t.tagName;' +
  "if(tag=='INPUT'||tag=='TEXTAREA'||tag=='SELECT'||" +
  '(t&&t.isContentEditable))return;' +
  'e.preventDefault();jumpLatest()});'),
  'PAGE End handler must mirror actionFor over unseenNew');
assert(page.includes(
  'function jumpLatest(){unseenNew=0;renderPill();' +
  'log.scrollTop=log.scrollHeight;body.focus()}'),
  'jumpLatest must stay the single jump path');
// ui-02 shortcuts and Enter-to-send untouched
assert(page.includes(
  "if(e.key=='Escape'&&replyTo&&(!ed||t==body))" +
  '{e.preventDefault();clearReply();body.focus()}' +
  "else if(e.key=='/'&&!ed&&!e.repeat)"),
  'ui-02 Escape/slash handler must stay intact');
assert(page.includes(
  "body.addEventListener('keydown',e=>{if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()})"),
  'Enter-to-send handler must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-jump-latest-key-ui17-ok');
