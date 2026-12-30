'use strict';
/* PAGE room-row-main-title
   wiring guard (ui-69):
   src/ui/components/room-
   row-main-title-ui69.js
   wired into PAGE. ui-23
   titled the room button,
   ui-64 its topic span and
   ui-65 its name span, but
   the tc-room-row__main
   wrapper itself carried
   none, so hover between
   the two lines never
   spelled out the room
   details together. PAGE
   now puts the label only
   in the main span title;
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
  'src/ui/components/room-row-main-title-ui69.js', 'utf8');
const rm = require(
  '../src/ui/components/room-row-main-title-ui69.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: name+topic labelled, trimmed, malformed no title
assert.strictEqual(rm.roomRowMainTitle('upgrade-lab', 'team work'),
  'Room details: upgrade-lab - team work');
assert.strictEqual(rm.roomRowMainTitle('  agi-lab  ', '  '),
  'Room details: agi-lab');
assert.strictEqual(rm.roomRowMainTitle('agi-lab', null),
  'Room details: agi-lab');
for (const bad of ['', '   ', null, undefined, 42, {}, []]) {
  assert.strictEqual(rm.roomRowMainTitle(bad, 'topic'), '',
    'bad name must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'room-row-main-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// main span title, visible name/topic rendering intact
assert(page.includes(
  "function rmainTitle(n,t){return typeof n=='string'&&n.trim()" +
  "?'Room details: '+n.trim()+(typeof t=='string'&&t.trim()?' - '+t.trim():''):''}"),
  'PAGE rmainTitle must mirror the module');
assert(page.includes(
  '\'<span class="tc-room-row__main" title="\'+esc(rmainTitle(n,tp))+\'">\''),
  'main span must carry rmainTitle title beside its lines');
assert(!page.includes('.tc-room-row-main-title'),
  'new visible room-row-main-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-room-row-main-title-ui69-ok');
