'use strict';
/* PAGE quote-body-title
   wiring guard (ui-61):
   src/ui/components/quote-
   body-title-ui61.js wired
   into PAGE. ui-21 titled
   the quote as a whole and
   ui-60 titled its agent
   span, but the tc-msg
   __quote-body span inside
   it carried no title, so
   hover on the truncated
   quoted text never spelled
   out that it is the quoted
   body, not the message
   body. PAGE now puts the
   body only in the quote
   body span title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/quote-body-title-ui61.js', 'utf8');
const qqb = require(
  '../src/ui/components/quote-body-title-ui61.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid body, malformed inputs
assert.strictEqual(qqb.quoteBodyTitle('ship it'),
  'Quoted body: ship it');
assert.strictEqual(qqb.quoteBodyTitle(' hello team '),
  'Quoted body: hello team');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(qqb.quoteBodyTitle(bad), '',
    'malformed body must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'quote-body-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, body only in the
// quote body span title, visible text intact
assert(page.includes(
  "function qqbTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Quoted body: '+x.trim():''}"),
  'PAGE qqbTitle must mirror the module');
assert(page.includes(
  '<span class="tc-msg__quote-body" title="' +
  "'+esc(qqbTitle(msgMap[m.rid].b))+'\">'+" +
  "esc(msgMap[m.rid].b.slice(0,80))+'</span>"),
  'quote body span must carry qqbTitle title beside its text');
assert(!page.includes('.tc-msg__quote-body-title'),
  'new visible quote-body-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-quote-body-title-ui61-ok');
