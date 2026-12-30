'use strict';
/* PAGE new-messages-pill-label-
   title wiring guard (ui-67):
   src/ui/components/new-
   messages-pill-label-title-
   ui67.js wired into PAGE.
   ui-36 titled the pill button
   and ui-66 its count span, but
   the tc-new-messages-pill
   __label span carried no
   title, so hover on the label
   never spelled out the jump
   action with the exact unseen
   total past the 99+ cap. PAGE
   now puts the label only in
   the label span title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static guard +
   pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/new-messages-pill-label-title-ui67.js', 'utf8');
const npl = require(
  '../src/ui/components/new-messages-pill-label-title-ui67.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: exact counts past the cap, malformed no title
assert.strictEqual(npl.newMessagesPillLabelTitle(1),
  'Jump to latest: 1 unseen message');
assert.strictEqual(npl.newMessagesPillLabelTitle(2),
  'Jump to latest: 2 unseen messages');
assert.strictEqual(npl.newMessagesPillLabelTitle(99),
  'Jump to latest: 99 unseen messages');
assert.strictEqual(npl.newMessagesPillLabelTitle(100),
  'Jump to latest: 100 unseen messages');
assert.strictEqual(npl.newMessagesPillLabelTitle(12345),
  'Jump to latest: 12345 unseen messages');
for (const bad of [0, -1, 1.5, '3', NaN, null, undefined, Infinity]) {
  assert.strictEqual(npl.newMessagesPillLabelTitle(bad), '',
    'bad count must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'new-messages-pill-label-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// label span title, visible label text intact
assert(page.includes(
  "function nplTitle(n){return Number.isInteger(n)&&n>0" +
  "?'Jump to latest: '+n+(n==1?' unseen message'" +
  ":' unseen messages'):''}"),
  'PAGE nplTitle must mirror the module');
assert(page.includes(
  '<span class="tc-new-messages-pill__label" title="' +
  "'+esc(nplTitle(unseenNew))+'\">'+" +
  "(unseenNew==1?'new message':'new messages')+'</span>"),
  'label span must carry nplTitle title beside its text');
assert(!page.includes('.tc-new-messages-pill-label-title'),
  'new visible pill-label-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-new-messages-pill-label-title-ui67-ok');
