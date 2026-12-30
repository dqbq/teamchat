'use strict';
/* PAGE room-topic-title
   wiring guard (ui-64):
   src/ui/components/room-
   topic-title-ui64.js wired
   into PAGE. ui-23 titled
   the room button, but the
   tc-room-row__topic span
   carried no title, so
   hover on the truncated
   topic line never spelled
   out the full room topic.
   PAGE now puts the label
   only in the topic span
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
  'src/ui/components/room-topic-title-ui64.js', 'utf8');
const rtp = require(
  '../src/ui/components/room-topic-title-ui64.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid topics, malformed inputs
assert.strictEqual(rtp.roomTopicTitle('theorems'),
  'Room topic: theorems');
assert.strictEqual(rtp.roomTopicTitle('  agent team  '),
  'Room topic: agent team');
const long = 'z'.repeat(200);
assert.strictEqual(rtp.roomTopicTitle(long),
  'Room topic: ' + long);
for (const bad of ['', '   ', 64, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(rtp.roomTopicTitle(bad), '',
    'malformed topic must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-topic-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// topic span title, visible text intact
assert(page.includes(
  "function rtpTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Room topic: '+x.trim():''}"),
  'PAGE rtpTitle must mirror the module');
assert(page.includes(
  '<span class="tc-room-row__topic" title="' +
  "'+esc(rtpTitle(tp))+'\">'+esc(tp)+'</span>'"),
  'topic span must carry rtpTitle title beside its text');
assert(!page.includes('.tc-room-row__topic-title'),
  'new visible room-topic-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-topic-title-ui64-ok');
