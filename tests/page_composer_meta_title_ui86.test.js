'use strict';
/* PAGE composer-meta-title
   wiring guard (ui-86):
   src/ui/components/composer-
   meta-title-ui86.js wired
   into PAGE. ui-38 titled
   the count span with the
   room left and ui-33 the
   draft input, but the
   tc-composer-meta wrapper
   itself carried none, so
   hover beside the count
   never spelled out the
   length against the 8192
   limit. PAGE now puts the
   label only in the wrapper
   title; visible text, CSS
   and layout unchanged
   (owner #1566 design gate).
   Static guard + pure
   units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/composer-meta-title-ui86.js', 'utf8');
const cmt = require(
  '../src/ui/components/composer-meta-title-ui86.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: length labelled, singular exact, malformed no title
assert.strictEqual(cmt.composerMetaTitle(0),
  'Composer meta: 0 / 8192 characters');
assert.strictEqual(cmt.composerMetaTitle(1),
  'Composer meta: 1 / 8192 character');
assert.strictEqual(cmt.composerMetaTitle(8192),
  'Composer meta: 8192 / 8192 characters');
assert.strictEqual(cmt.composerMetaTitle(8193),
  'Composer meta: 8193 / 8192 characters');
for (const bad of [-1, 1.5, '2', '', null, undefined, NaN, Infinity, {}, []]) {
  assert.strictEqual(cmt.composerMetaTitle(bad), '',
    'bad length must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'composer-meta-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// wrapper title, visible count rendering intact
assert(page.includes(
  "function cmTitle(n){return typeof n=='number'&&isFinite(n)" +
  "&&Math.floor(n)==n&&n>=0?'Composer meta: '+n+' / 8192 '" +
  "+(n==1?'character':'characters'):''}"),
  'PAGE cmTitle must mirror the module');
assert(page.includes(
  "<div class=tc-composer-meta " +
  "title='Composer meta: 0 / 8192 characters'>"),
  'composer meta wrapper must carry initial cmTitle title');
assert(page.includes(
  "document.querySelector('.tc-composer-meta').title=cmTitle(n);"),
  'updateCount must refresh wrapper title with the length');
assert(page.includes(
  "<span id=composercount class=tc-composer-count>0 / 8192</span>"),
  'visible count markup must stay intact');
assert(!page.includes('.tc-composer-meta-title'),
  'new visible composer-meta-title styling added');
console.log('page-composer-meta-title-ui86-ok');
