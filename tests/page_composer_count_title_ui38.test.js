'use strict';
/* PAGE composer-count-title
   wiring guard (ui-38): src/ui/
   components/composer-count-
   title-ui38.js wired into PAGE.
   ui-33 titled the draft input,
   ui-34 Send, but the count
   showed only "N / 8192" with
   no title spelling out room
   left or overage. PAGE now
   puts the label only in the
   count span title; visible
   count, aria-describedby, CSS
   and layout unchanged (owner
   #1566 design gate). Static
   guard + pure units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/composer-count-title-ui38.js', 'utf8');
const cc = require(
  '../src/ui/components/composer-count-title-ui38.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: remaining, at-limit, over, singular edges
assert.strictEqual(cc.composerCountTitle(0),
  '8192 characters remaining');
assert.strictEqual(cc.composerCountTitle(8191),
  '1 character remaining');
assert.strictEqual(cc.composerCountTitle(8192),
  '0 characters remaining');
assert.strictEqual(cc.composerCountTitle(8193),
  '1 character over the 8192 limit');
assert.strictEqual(cc.composerCountTitle(9000),
  '808 characters over the 8192 limit');
for (const bad of [-1, 1.5, NaN, '10', '', null, undefined, {}, []]) {
  assert.strictEqual(cc.composerCountTitle(bad), '',
    'malformed length must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'composer-count-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// count span title, visible count + describedby intact
assert(page.includes(
  "function ccTitle(n){return n>8192?(n-8192)+" +
  "((n-8192)==1?' character':' characters')+" +
  "' over the 8192 limit':(8192-n)+" +
  "((8192-n)==1?' character':' characters')+' remaining'}"),
  'PAGE ccTitle must mirror the module');
assert(page.includes('composercount.title=ccTitle(n);'),
  'updateCount must set the count title from ccTitle');
assert(page.includes(
  '<span id=composercount class=tc-composer-count>0 / 8192</span>'),
  'visible count markup must stay intact');
assert(page.includes('aria-describedby=composercount'),
  'message input must stay described by the count');
assert(!page.includes('.tc-composer-count-title'),
  'new visible composer-count-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-composer-count-title-ui38-ok');
