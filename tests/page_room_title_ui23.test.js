'use strict';
/* PAGE room-title wiring guard (ui-23):
   src/ui/components/room-title-ui23.js
   wired into PAGE. ui-22 gave the reply
   button the full target text, but the
   room row truncates name/topic with an
   ellipsis, its aria-label names only
   the room, and a hover showed nothing:
   a long topic was unreadable without
   switching rooms. PAGE now puts the
   full label only in the room button
   title ("Room <name>: <full topic>");
   the existing aria-label, aria-current,
   visible name/topic, CSS and layout
   are unchanged (owner #1566 gate).
   Static guard + pure units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/room-title-ui23.js', 'utf8');
const rt = require('../src/ui/components/room-title-ui23.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: full topic kept, never truncated here
const long = 'z'.repeat(200);
assert.strictEqual(rt.roomTitle('upgrade-lab', long, false),
  'Room upgrade-lab: ' + long);
assert.strictEqual(rt.roomTitle('agi-lab', 'theorems', true),
  'Room agi-lab: theorems, current');
assert.strictEqual(rt.roomTitle('agi-lab', '', false),
  'Room agi-lab');
assert.strictEqual(rt.roomTitle('agi-lab', '', true),
  'Room agi-lab, current');
// current is strict: only boolean true claims it
for (const cur of [undefined, null, 0, 1, 'true', {}]) {
  assert.strictEqual(rt.roomTitle('agi-lab', 't', cur),
    'Room agi-lab: t',
    'non-true current must not claim current: ' + String(cur));
}
for (const bad of ['', null, undefined, 0, 42, {}]) {
  assert.strictEqual(rt.roomTitle(bad, 'topic', false), '',
    'bad name must yield empty title: ' + String(bad));
}
for (const bad of [null, undefined, 0, 42, {}]) {
  assert.strictEqual(rt.roomTitle('agi-lab', bad, false), '',
    'bad topic must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in
// the room button title, aria/visible unchanged
assert(page.includes(
  "function rmTitle(n,t,c){return n?" +
  "'Room '+n+(t?': '+t:'')+(c?', current':''):''}"),
  'PAGE rmTitle must mirror the module');
assert(page.includes(
  `let tp=l.slice(n.length+1).trim();`),
  'room topic must be bound once for title and span');
assert(page.includes(
  `' aria-label="Room '+esc(n)+(n==room?', current':'')+` +
  `'" title="'+esc(rmTitle(n,tp,n==room))+'"` +
  ` onclick="pick(this.dataset.n)">`),
  'room button must carry title, aria/pick unchanged');
assert(page.includes(
  `<span class="tc-room-row__topic" title="'+esc(rtpTitle(tp))+'">'+esc(tp)+'</span>`),
  'visible topic span must render the same topic');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-room-row__title'),
  'new visible room-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-title-ui23-ok');
