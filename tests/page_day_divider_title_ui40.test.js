'use strict';
/* PAGE day-divider-title wiring
   guard (ui-40): src/ui/
   components/day-divider-
   title-ui40.js wired into
   PAGE. The day divider carried
   role=separator and aria-label,
   but no title, so hover never
   spelled out that messages
   below belong to that day.
   PAGE now puts the label only
   in the divider title; visible
   label, aria-label, CSS and
   layout unchanged (owner
   #1566 design gate). Static
   guard + pure units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/day-divider-title-ui40.js', 'utf8');
const dd = require(
  '../src/ui/components/day-divider-title-ui40.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: day labels and malformed inputs
assert.strictEqual(dd.dayDividerTitle('Today'),
  'Messages from Today');
assert.strictEqual(dd.dayDividerTitle('Yesterday'),
  'Messages from Yesterday');
assert.strictEqual(dd.dayDividerTitle('30 December 2026'),
  'Messages from 30 December 2026');
for (const bad of ['', null, undefined, 0, 1, {}, []]) {
  assert.strictEqual(dd.dayDividerTitle(bad), '',
    'malformed day label must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'day-divider-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// divider title, aria-label + visible label intact
assert(page.includes(
  "function ddTitle(x){return x?'Messages from '+x:''}"),
  'PAGE ddTitle must mirror the module');
assert(page.includes(
  '<div class="tc-day-divider" role="separator" aria-label="' +
  '\'+esc(lab)+\'" title="' +
  '\'+esc(ddTitle(lab))+\'"><span class="tc-day-divider__label" title="' +
  '\'+esc(ddlTitle(lab))+\'">'),
  'day divider must carry ddTitle title beside aria-label');
assert(!page.includes('.tc-day-divider-title'),
  'new visible day-divider-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-day-divider-title-ui40-ok');
