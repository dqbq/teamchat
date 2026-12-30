'use strict';
/* PAGE quote-label wiring guard (ui-21):
   src/ui/components/quote-label-ui21.js wired
   into PAGE. The reply quote strip truncates
   the quoted body at 80 chars with no
   ellipsis and no way to read the rest: a
   hover showed nothing, a screen reader
   heard a cut-off fragment. PAGE now puts
   the full label only in the quote span
   title and aria-label ("Replying to
   <agent>: <full body>", id fallback
   "Replying to message #N"); visible text,
   CSS and layout are unchanged (owner
   #1566 design gate). Static guard + pure
   units; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/quote-label-ui21.js', 'utf8');
const ql = require('../src/ui/components/quote-label-ui21.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: full body kept, never truncated here
const long = 'x'.repeat(200);
assert.strictEqual(ql.quoteLabel('ui-20', long),
  'Replying to ui-20: ' + long);
assert.strictEqual(ql.quoteLabel('you', 'ship it'),
  'Replying to you: ship it');
assert.strictEqual(ql.quoteLabel('you', ' '),
  'Replying to you:  ');
for (const bad of ['', null, undefined, 0, 42, {}]) {
  assert.strictEqual(ql.quoteLabel(bad, 'body'), '',
    'bad agent must yield empty label: ' + String(bad));
  assert.strictEqual(ql.quoteLabel('you', bad), '',
    'bad body must yield empty label: ' + String(bad));
}
assert.strictEqual(ql.quoteIdLabel(1870),
  'Replying to message #1870');
for (const bad of [0, -1, 1.5, NaN, '1870', null, undefined]) {
  assert.strictEqual(ql.quoteIdLabel(bad), '',
    'bad id must yield empty label: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'quote-label module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in
// title + aria-label on the existing quote span
assert(page.includes(
  "function qLabel(a,b){return a&&b?" +
  "'Replying to '+a+': '+b:''}" +
  "function qIdLabel(id){return id>0?" +
  "'Replying to message #'+id:''}"),
  'PAGE qLabel/qIdLabel must mirror the module');
assert(page.includes(
  "let ql=m.rid&&msgMap[m.rid]?" +
  "qLabel(msgMap[m.rid].a,msgMap[m.rid].b):" +
  "m.rid?qIdLabel(m.rid):'';"),
  'ql must derive from the quoted message or its id');
assert(page.includes(
  `'<span class="q tc-msg__quote"'` +
  `+(ql?' title="'+esc(ql)+'" aria-label="'+esc(ql)+'"':'')+'>` +
  `<span class="tc-msg__quote-agent" title="'+esc(qqaTitle(msgMap[m.rid].a))+'">'+esc(msgMap[m.rid].a)+':</span>` +
  `<span class="tc-msg__quote-body" title="'+esc(qqbTitle(msgMap[m.rid].b))+'">` +
  `'+esc(msgMap[m.rid].b.slice(0,80))+'</span></span>'`),
  'known quote must carry title/aria-label, visible text unchanged');
assert(page.includes(
  `'<span class="q tc-msg__quote"'` +
  `+(ql?' title="'+esc(ql)+'" aria-label="'+esc(ql)+'"':'')+'>` +
  `<span class="tc-msg__quote-id" title="'+esc(qqiTitle(m.rid))+'">reply to #'+m.rid+'</span></span>'`),
  'id fallback quote must carry title/aria-label, words unchanged');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-msg__quote-label'),
  'new visible quote-label styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-quote-label-ui21-ok');
