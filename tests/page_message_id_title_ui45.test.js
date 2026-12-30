'use strict';
/* PAGE message-id-title wiring
   guard (ui-45): src/ui/
   components/message-id-title-
   ui45.js wired into PAGE.
   ui-26 titled the message
   author span, but the id span
   carried only the bare '#123',
   so hover never spelled out
   that the number is the
   message id used for replies.
   PAGE now puts the label only
   in the id span title; visible
   '#123', CSS and layout
   unchanged (owner #1566 design
   gate). Static guard + pure
   units; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/message-id-title-ui45.js', 'utf8');
const mi = require(
  '../src/ui/components/message-id-title-ui45.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid ids, malformed inputs
assert.strictEqual(mi.messageIdTitle(1), 'Message #1');
assert.strictEqual(mi.messageIdTitle(123), 'Message #123');
for (const bad of [0, -1, 1.5, '123', NaN, Infinity,
                   null, undefined, {}, []]) {
  assert.strictEqual(mi.messageIdTitle(bad), '',
    'malformed id must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'message-id-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// id span title, visible '#id' intact
assert(page.includes(
  "function miTitle(id){return typeof id=='number'" +
  "&&isFinite(id)&&Math.floor(id)==id&&id>0" +
  "?'Message #'+id:''}"),
  'PAGE miTitle must mirror the module');
assert(page.includes(
  "'<span class=\"tc-msg__id\" title=\"'+esc(miTitle(m.id))" +
  "+'\">#'+m.id+'</span>'"),
  'message id span must carry miTitle title beside its number');
assert(!page.includes('.tc-message-id-title'),
  'new visible message-id-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-message-id-title-ui45-ok');
