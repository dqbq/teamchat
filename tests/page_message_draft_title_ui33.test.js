'use strict';
/* PAGE message-draft-title wiring
   guard (ui-33): src/ui/
   components/message-draft-
   title-ui33.js wired into PAGE.
   ui-31/ui-32 titled the Name
   and owner-token inputs, but
   the message field itself
   showed nothing on hover, so
   an empty draft and a long
   one looked the same away
   from the count below. PAGE
   now puts the draft-length
   label only in the input
   title, refreshed on input;
   the visible field, CSS and
   layout are unchanged (owner
   #1566 design gate). The
   draft text is never echoed.
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/message-draft-title-ui33.js', 'utf8');
const md = require(
  '../src/ui/components/message-draft-title-ui33.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: length exact, draft never echoed
assert.strictEqual(md.messageDraftTitle(''),
  'No message draft');
assert.strictEqual(md.messageDraftTitle('x'),
  'Message draft: 1 character');
assert.strictEqual(md.messageDraftTitle('hello team'),
  'Message draft: 10 characters');
assert(!md.messageDraftTitle('hello team')
  .includes('hello'),
  'title must never echo the draft text');
for (const bad of [1, null, undefined, NaN, {}, []]) {
  assert.strictEqual(md.messageDraftTitle(bad), '',
    'bad value must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'message-draft-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// input title, visible field unchanged
assert(page.includes(
  "function mdTitle(v){return v?'Message draft: '+v.length+" +
  "(v.length==1?' character':' characters'):'No message draft'}"),
  'PAGE mdTitle must mirror the module');
assert(page.includes(
  'body.title=mdTitle(body.value);' +
  "body.addEventListener('input',function(){body.title=mdTitle(body.value)});"),
  'message-draft title must set at startup and refresh on input');
assert(!page.includes('body.value.length'),
  'draft title must not disturb the payload count guard');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-message-draft-title'),
  'new visible message-draft-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-message-draft-title-ui33-ok');
