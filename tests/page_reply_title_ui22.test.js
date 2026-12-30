'use strict';
/* PAGE reply-title wiring guard (ui-22):
   src/ui/components/reply-title-ui22.js
   wired into PAGE. ui-21 gave the quote
   strip the full quoted text, but the
   reply button only named id+agent: a
   hover showed nothing, so the reply
   target could not be confirmed on a
   long message. PAGE now puts the full
   label only in the reply button title
   ("Reply to <agent>: <full body>");
   the existing aria-label, visible
   "reply" text, CSS and layout are
   unchanged (owner #1566 design gate).
   Static guard + pure units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/reply-title-ui22.js', 'utf8');
const rt = require('../src/ui/components/reply-title-ui22.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: full body kept, never truncated here
const long = 'y'.repeat(200);
assert.strictEqual(rt.replyTitle('ui-21', long),
  'Reply to ui-21: ' + long);
assert.strictEqual(rt.replyTitle('you', 'ship it'),
  'Reply to you: ship it');
assert.strictEqual(rt.replyTitle('you', ' '),
  'Reply to you:  ');
for (const bad of ['', null, undefined, 0, 42, {}]) {
  assert.strictEqual(rt.replyTitle(bad, 'body'), '',
    'bad agent must yield empty title: ' + String(bad));
  assert.strictEqual(rt.replyTitle('you', bad), '',
    'bad body must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'reply-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in
// the reply button title, aria-label unchanged
assert(page.includes(
  "function rTitle(a,b){return a&&b?" +
  "'Reply to '+a+': '+b:''}"),
  'PAGE rTitle must mirror the module');
assert(page.includes(
  `aria-label="Reply to message '+m.id+` +
  `' from '+esc(m.a)+'" title="'+esc(rTitle(m.a,m.b))+'"` +
  ` onclick=setReply('+m.id+')>reply</button>`),
  'reply button must carry title, aria/visible text unchanged');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-msg__reply-title'),
  'new visible reply-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-reply-title-ui22-ok');
