'use strict';
/* PAGE task-section-count-title
   wiring guard (ui-44): src/ui/
   components/task-section-count-
   title-ui44.js wired into PAGE.
   ui-30 titled the tasks head
   with both totals, but each
   task-panel section count span
   carried only the bare number
   (aria-hidden), so hover never
   spelled out whether it counts
   owner orders or engineer
   tasks. PAGE now puts the
   label only in the count span
   title; visible number,
   aria-hidden, CSS and layout
   unchanged (owner #1566 design
   gate). Static guard + pure
   units; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-section-count-title-ui44.js', 'utf8');
const sc = require(
  '../src/ui/components/task-section-count-title-ui44.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: both kinds, singular/plural, malformed inputs
assert.strictEqual(sc.taskSectionCountTitle('orders', 1),
  '1 owner order');
assert.strictEqual(sc.taskSectionCountTitle('orders', 3),
  '3 owner orders');
assert.strictEqual(sc.taskSectionCountTitle('tasks', 1),
  '1 engineer task');
assert.strictEqual(sc.taskSectionCountTitle('tasks', 0),
  '0 engineer tasks');
for (const bad of [['order', 1], ['task', 1], ['', 1],
                   [null, 1], [undefined, 1], [{}, 1],
                   ['orders', -1], ['orders', 1.5],
                   ['orders', '3'], ['tasks', NaN],
                   ['tasks', Infinity], ['tasks', null]]) {
  assert.strictEqual(sc.taskSectionCountTitle(bad[0], bad[1]), '',
    'malformed kind/count must yield empty title: ' +
    String(bad[0]) + '/' + String(bad[1]));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-section-count-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// count span title, aria-hidden + visible number intact
assert(page.includes(
  "function scTitle(k,n){return (k=='orders'||k=='tasks')" +
  "&&typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0" +
  "?n+(k=='orders'?(n==1?' owner order':' owner orders')" +
  ":(n==1?' engineer task':' engineer tasks')):''}"),
  'PAGE scTitle must mirror the module');
assert(page.includes(
  "</h4><span title=\"'+esc(scTitle(kind,n))+'\" " +
  "class=\"tc-task-panel__count\" aria-hidden=\"true\">'+n+'</span></div>"),
  'section count span must carry scTitle title beside its number');
assert(!page.includes('.tc-task-section-count-title'),
  'new visible task-section-count-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-section-count-title-ui44-ok');
