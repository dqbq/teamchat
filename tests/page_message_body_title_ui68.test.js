'use strict';
/* PAGE message-body-title
   wiring guard (ui-68):
   src/ui/components/message-
   body-title-ui68.js wired
   into PAGE. The agent, id,
   time, quote and mention
   spans all carry titles,
   but the tc-msg__body
   paragraph itself carried
   none, so hover on the
   body never spelled out
   that this text is the
   message body, not the
   quoted body above it.
   PAGE now puts the label
   only in the body paragraph
   title; visible text, CSS
   and layout unchanged
   (owner #1566 design
   gate). Static guard +
   pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/message-body-title-ui68.js', 'utf8');
const mb = require(
  '../src/ui/components/message-body-title-ui68.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: body labelled, trimmed, malformed no title
assert.strictEqual(mb.messageBodyTitle('hello team'),
  'Message body: hello team');
assert.strictEqual(mb.messageBodyTitle('  padded  '),
  'Message body: padded');
assert.strictEqual(mb.messageBodyTitle('@brainGAS order dao'),
  'Message body: @brainGAS order dao');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(mb.messageBodyTitle(bad), '',
    'bad body must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'message-body-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// body paragraph title, visible body rendering intact
assert(page.includes(
  "function mbTitle(x){return typeof x=='string'&&x.trim()" +
  "?'Message body: '+x.trim():''}"),
  'PAGE mbTitle must mirror the module');
assert(page.includes(
  '\'<p class="tc-msg__body" title="\'+esc(mbTitle(m.b))+\'">' +
  '\'+mentionHtml(m.b)+\'</p>\''),
  'body paragraph must carry mbTitle title beside its text');
assert(!page.includes('.tc-message-body-title'),
  'new visible message-body-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-message-body-title-ui68-ok');
