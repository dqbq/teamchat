'use strict';
/* PAGE day-divider-label-
   title wiring guard (ui-59):
   src/ui/components/day-
   divider-label-title-ui59.js
   wired into PAGE. ui-40
   titled the divider, but the
   tc-day-divider__label span
   inside it carried no title,
   so hover on the day text
   never spelled out that it
   is the divider label, not
   the divider itself. PAGE
   now puts the label only in
   the divider label span
   title; visible text, CSS
   and layout unchanged (owner
   #1566 design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/day-divider-label-title-ui59.js', 'utf8');
const ddl = require(
  '../src/ui/components/day-divider-label-title-ui59.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid label, malformed inputs
assert.strictEqual(ddl.dayDividerLabelTitle('Today'),
  'Day divider label: Today');
assert.strictEqual(ddl.dayDividerLabelTitle(' Yesterday '),
  'Day divider label: Yesterday');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(ddl.dayDividerLabelTitle(bad), '',
    'malformed label must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'day-divider-label-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// divider label span title, visible text intact
assert(page.includes(
  "function ddlTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Day divider label: '+x.trim():''}"),
  'PAGE ddlTitle must mirror the module');
assert(page.includes(
  '<span class="tc-day-divider__label" title="' +
  "'+esc(ddlTitle(lab))+'\">'+esc(lab)+'</span></div>"),
  'divider label span must carry ddlTitle title beside its text');
assert(!page.includes('.tc-day-divider-label-title'),
  'new visible day-divider-label-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-day-divider-label-title-ui59-ok');
