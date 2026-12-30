'use strict';
/* PAGE room-name-title
   wiring guard (ui-65):
   src/ui/components/room-
   name-title-ui65.js wired
   into PAGE. ui-23 titled
   the room button and ui-64
   its topic span, but the
   tc-room-row__name span
   carried no title, so
   hover on the truncated
   name line never spelled
   out the full room name.
   PAGE now puts the label
   only in the name span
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
  'src/ui/components/room-name-title-ui65.js', 'utf8');
const rnm = require(
  '../src/ui/components/room-name-title-ui65.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid names, malformed inputs
assert.strictEqual(rnm.roomNameTitle('upgrade-lab'),
  'Room name: upgrade-lab');
assert.strictEqual(rnm.roomNameTitle('  agi-lab  '),
  'Room name: agi-lab');
const long = 'z'.repeat(200);
assert.strictEqual(rnm.roomNameTitle(long),
  'Room name: ' + long);
for (const bad of ['', '   ', 65, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(rnm.roomNameTitle(bad), '',
    'malformed name must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-name-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// name span title, visible text intact
assert(page.includes(
  "function rnmTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Room name: '+x.trim():''}"),
  'PAGE rnmTitle must mirror the module');
assert(page.includes(
  '<span class="tc-room-row__name" title="' +
  "'+esc(rnmTitle(n))+'\"># '+esc(n)+'</span>'"),
  'name span must carry rnmTitle title beside its text');
assert(!page.includes('.tc-room-row__name-title'),
  'new visible room-name-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-name-title-ui65-ok');
