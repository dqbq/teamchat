'use strict';
/* PAGE quote-id-title
   wiring guard (ui-62):
   src/ui/components/quote-
   id-title-ui62.js wired
   into PAGE. ui-21 titled
   the quote as a whole,
   ui-60 its agent span and
   ui-61 its body span, but
   the unknown-quote
   fallback tc-msg__quote-id
   span carried no title, so
   hover on 'reply to #123'
   never spelled out that
   the number is the quoted
   message id. PAGE now puts
   the label only in the
   quote id span title;
   visible text, CSS and
   layout unchanged (owner
   #1566 design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/quote-id-title-ui62.js', 'utf8');
const qqi = require(
  '../src/ui/components/quote-id-title-ui62.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid id, malformed inputs
assert.strictEqual(qqi.quoteIdTitle(1870),
  'Quoted message #1870');
assert.strictEqual(qqi.quoteIdTitle(1),
  'Quoted message #1');
for (const bad of [0, -1, 1.5, NaN, Infinity, '1870',
                   '', null, undefined, {}, [], true]) {
  assert.strictEqual(qqi.quoteIdTitle(bad), '',
    'malformed id must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'quote-id-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// quote id span title, visible text intact
assert(page.includes(
  "function qqiTitle(id){return typeof id=='number'" +
  "&&isFinite(id)&&Math.floor(id)===id&&id>0" +
  "?'Quoted message #'+id:''}"),
  'PAGE qqiTitle must mirror the module');
assert(page.includes(
  '<span class="tc-msg__quote-id" title="' +
  "'+esc(qqiTitle(m.rid))+'\">reply to #'+m.rid+" +
  "'</span>"),
  'quote id span must carry qqiTitle title beside its text');
assert(!page.includes('.tc-msg__quote-id-title'),
  'new visible quote-id-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-quote-id-title-ui62-ok');
