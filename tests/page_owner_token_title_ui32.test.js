'use strict';
/* PAGE owner-token-title wiring
   guard (ui-32): src/ui/
   components/owner-token-title-
   ui32.js wired into PAGE.
   ui-31 titled the Name input
   with the posting identity, but
   the password field beside it
   showed nothing on hover, so a
   set token and an empty one
   looked the same until a post
   was refused. PAGE now puts
   the set-or-not label only in
   the input title, refreshed on
   input; the visible field, CSS
   and layout are unchanged
   (owner #1566 design gate).
   The secret value is never
   echoed into the title.
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/owner-token-title-ui32.js', 'utf8');
const ot = require(
  '../src/ui/components/owner-token-title-ui32.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: state exact, secret never echoed
assert.strictEqual(ot.ownerTokenTitle('s3cret-value'),
  'Owner token set');
assert(!ot.ownerTokenTitle('s3cret-value')
  .includes('s3cret-value'),
  'title must never echo the token value');
assert.strictEqual(ot.ownerTokenTitle(' '),
  'Owner token set');
assert.strictEqual(ot.ownerTokenTitle(''),
  'No owner token set');
for (const bad of [1, null, undefined, NaN, {}, []]) {
  assert.strictEqual(ot.ownerTokenTitle(bad), '',
    'bad value must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'owner-token-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// input title, visible field unchanged
assert(page.includes(
  "function otTitle(v){return v?'Owner token set':'No owner token set'}"),
  'PAGE otTitle must mirror the module');
assert(page.includes(
  'ownertoken.title=otTitle(ownertoken.value);' +
  "ownertoken.addEventListener('input',function(){ownertoken.title=otTitle(ownertoken.value)});"),
  'owner-token title must set at startup and refresh on input');
assert(page.includes(
  "<input id=ownertoken type=password class=tc-app-header__input " +
  "size=14 autocomplete=off aria-label='Owner token (if set)' " +
  "placeholder='owner token (if set)'>"),
  'owner-token input markup must stay byte-identical');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-owner-token-title'),
  'new visible owner-token-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-owner-token-title-ui32-ok');
