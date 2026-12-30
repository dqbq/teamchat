'use strict';
/* PAGE message-head-title
   wiring guard (ui-70):
   src/ui/components/message-
   head-title-ui70.js wired
   into PAGE. ui-26 titled
   the agent span, ui-45
   its id span and ui-18
   its time element, but
   the tc-msg__head header
   wrapper itself carried
   none, so hover between
   those pieces never
   spelled out the message
   header together. PAGE
   now puts the label only
   in the header title;
   visible text, CSS and
   layout unchanged (owner
   #1566 design gate).
   Static guard + pure
   units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/message-head-title-ui70.js', 'utf8');
const mh = require(
  '../src/ui/components/message-head-title-ui70.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: agent+id labelled, trimmed, malformed no title
assert.strictEqual(mh.messageHeadTitle('ui-70', 3843),
  'Message header: #3843 from ui-70');
assert.strictEqual(mh.messageHeadTitle('  ui-70  ', null),
  'Message header: from ui-70');
assert.strictEqual(mh.messageHeadTitle('ui-70', 0),
  'Message header: from ui-70');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(mh.messageHeadTitle(bad, 7), '',
    'bad agent must yield empty title: ' + String(bad));
}
for (const badId of [-1, 1.5, '7', NaN, Infinity, {}]) {
  assert.strictEqual(mh.messageHeadTitle('ui-70', badId), '',
    'bad id must yield empty title: ' + String(badId));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'message-head-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// header title, visible agent/id/time rendering intact
assert(page.includes(
  "function mhTitle(a,id){return typeof a=='string'&&a.trim()" +
  "?(id===undefined||id===null||id===0?'Message header: from '+a.trim()" +
  ":(typeof id=='number'&&isFinite(id)&&Math.floor(id)===id&&id>0" +
  "?'Message header: #'+id+' from '+a.trim():'')):''}"),
  'PAGE mhTitle must mirror the module');
assert(page.includes(
  '\'<header class="tc-msg__head" title="\'+esc(mhTitle(m.a,m.id))+\'">' +
  '<span class="a tc-msg__agent" title="\''),
  'header must carry mhTitle title beside its pieces');
assert(!page.includes('.tc-message-head-title'),
  'new visible message-head-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-message-head-title-ui70-ok');
