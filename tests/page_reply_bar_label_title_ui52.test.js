'use strict';
/* PAGE reply-bar-label-title
   wiring guard (ui-52):
   src/ui/components/reply-
   bar-label-title-ui52.js
   wired into PAGE. ui-50
   titled the reply-bar agent
   span and ui-51 the quote
   span, but the reply-bar
   label span carried no
   title, so hover never
   spelled out which message
   the reply targets. PAGE now
   puts the label only in the
   label span title; visible
   label, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/reply-bar-label-title-ui52.js', 'utf8');
const rbl = require(
  '../src/ui/components/reply-bar-label-title-ui52.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid ids, malformed inputs
assert.strictEqual(rbl.replyBarLabelTitle(1),
  'Replying to message #1');
assert.strictEqual(rbl.replyBarLabelTitle(3046),
  'Replying to message #3046');
for (const bad of [0, -1, 1.5, '3', '', null, undefined,
                   {}, [], true]) {
  assert.strictEqual(rbl.replyBarLabelTitle(bad), '',
    'malformed id must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'reply-bar-label-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// label span title, visible label intact
assert(page.includes(
  "function rblTitle(id){return Number.isInteger(id)" +
  "&&id>0?'Replying to message #'+id:''}"),
  'PAGE rblTitle must mirror the module');
assert(page.includes(
  "<span class=\"tc-reply-bar__label\" title=\"'+esc(rblTitle(id))" +
  "+'\">Replying to #'+id+'</span>'"),
  'reply label span must carry rblTitle title beside its label');
assert(!page.includes('.tc-reply-bar-label-title'),
  'new visible reply-bar-label-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-reply-bar-label-title-ui52-ok');
