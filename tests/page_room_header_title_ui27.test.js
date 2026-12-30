'use strict';
/* PAGE room-header-title wiring guard
   (ui-27): src/ui/components/
   room-header-title-ui27.js wired
   into PAGE. ui-23 gave the room
   button the full name/topic on
   hover, but the room header heading
   is ellipsis-clipped and a hover
   showed nothing: a long current
   room name was unreadable in the
   header. PAGE now puts the full
   label only in the heading title
   ("Current room: <name>"); the
   visible room name, CSS and layout
   are unchanged (owner #1566 gate).
   Static guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/room-header-title-ui27.js', 'utf8');
const rh = require(
  '../src/ui/components/room-header-title-ui27.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: full name kept, never truncated here
const long = 'r'.repeat(200);
assert.strictEqual(rh.roomHeaderTitle(long),
  'Current room: ' + long);
assert.strictEqual(rh.roomHeaderTitle('upgrade-lab'),
  'Current room: upgrade-lab');
for (const bad of ['', null, undefined, 0, 42, {}]) {
  assert.strictEqual(rh.roomHeaderTitle(bad), '',
    'bad name must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-header-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// heading title, visible room name unchanged
assert(page.includes(
  "function rhTitle(n){return n?'Current room: '+n:''}"),
  'PAGE rhTitle must mirror the module');
assert(page.includes(
  "<h3 id=title class=tc-room-header__title " +
  "title='Current room: __ROOM__'>__ROOM__</h3>"),
  'heading must carry title, visible room unchanged');
assert(page.includes(
  'title.textContent=n;title.title=rhTitle(n);renderPill();'),
  'pick() must update heading title with the room');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-room-header-title'),
  'new visible room-header-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-header-title-ui27-ok');
