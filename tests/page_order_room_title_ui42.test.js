'use strict';
/* PAGE order-room-title wiring
   guard (ui-42): src/ui/
   components/order-room-
   title-ui42.js wired into
   PAGE. ui-39 titled the order
   card and ui-41 its status
   badge, but the card footer
   room span carried only the
   bare room name, so hover
   never spelled out that the
   name is the room the order
   belongs to. PAGE now puts
   the label only in the room
   span title; visible name,
   card aria-label, CSS and
   layout unchanged (owner
   #1566 design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/order-room-title-ui42.js', 'utf8');
const or = require(
  '../src/ui/components/order-room-title-ui42.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: room names and malformed inputs
assert.strictEqual(or.orderRoomTitle('upgrade-lab'),
  'Order room: upgrade-lab');
assert.strictEqual(or.orderRoomTitle('agi-lab'),
  'Order room: agi-lab');
for (const bad of ['', null, undefined, 0, 1, {}, []]) {
  assert.strictEqual(or.orderRoomTitle(bad), '',
    'malformed room name must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'order-room-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// room span title, card aria-label + visible name intact
assert(page.includes(
  "function orTitle(x){return x?'Order room: '+x:''}"),
  'PAGE orTitle must mirror the module');
assert(page.includes(
  '\'<span class="tc-order-card__room" title="\'+esc(orTitle(tasksRoom))+\'">\'' +
  '+esc(tasksRoom)+\'</span></footer></article>\''),
  'order room span must carry orTitle title beside its name');
assert(!page.includes('.tc-order-room-title'),
  'new visible order-room-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-order-room-title-ui42-ok');
