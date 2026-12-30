'use strict';
/* PAGE new-messages-pill-title
   wiring guard (ui-36): src/ui/
   components/new-messages-pill-
   title-ui36.js wired into PAGE.
   ui-34 titled the Send button
   and ui-35 the Cancel button,
   but the new-messages pill
   showed nothing on hover, so
   its count and jump action
   were only in its aria-label.
   PAGE now puts the label only
   in the pill button title;
   visible pill, aria-label,
   CSS and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/new-messages-pill-title-ui36.js', 'utf8');
const np = require(
  '../src/ui/components/new-messages-pill-title-ui36.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: singular, plural, 99+ cap, malformed no title
assert.strictEqual(np.newMessagesPillTitle(1),
  '1 new message, jump to latest');
assert.strictEqual(np.newMessagesPillTitle(2),
  '2 new messages, jump to latest');
assert.strictEqual(np.newMessagesPillTitle(99),
  '99 new messages, jump to latest');
assert.strictEqual(np.newMessagesPillTitle(100),
  '99+ new messages, jump to latest');
for (const bad of [0, -1, 1.5, '3', NaN, null, undefined, Infinity]) {
  assert.strictEqual(np.newMessagesPillTitle(bad), '',
    'bad count must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'new-messages-pill-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// pill button title, aria-label contract intact
assert(page.includes(
  "function npTitle(n){return n>0?(n>99?'99+':n)+" +
  "(n==1?' new message':' new messages')+', jump to latest':''}"),
  'PAGE npTitle must mirror the module');
assert(page.includes(
  'class="tc-new-messages-pill" ' +
  'data-action="scroll-to-latest" ' +
  'aria-label="\'+c+(unseenNew==1?\' new message\':\' new messages\')+' +
  '\', jump to latest" ' +
  'title="\'+esc(npTitle(unseenNew))+\'" ' +
  'onclick=jumpLatest()>'),
  'pill button must carry npTitle title, aria-label intact');
// pill lifecycle untouched: renderPill/jumpLatest as before
assert(page.includes(
  'function renderPill(){if(pillShown==unseenNew)return;' +
  'pillShown=unseenNew;'),
  'renderPill focus-survives-polls contract must stay intact');
assert(page.includes(
  'function jumpLatest(){unseenNew=0;renderPill();' +
  'log.scrollTop=log.scrollHeight;body.focus()}'),
  'jumpLatest contract must stay intact');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-new-messages-pill-title'),
  'new visible new-messages-pill-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-new-messages-pill-title-ui36-ok');
