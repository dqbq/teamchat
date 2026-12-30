'use strict';
/* PAGE reply-bar-quote-title
   wiring guard (ui-51):
   src/ui/components/reply-
   bar-quote-title-ui51.js
   wired into PAGE. ui-50
   titled the reply-bar agent
   span, but the reply-bar
   quote span is ellipsis-
   truncated and carried no
   title, so hover never
   revealed the full quoted
   text. PAGE now puts the
   label only in the quote
   span title; visible quote,
   CSS and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/reply-bar-quote-title-ui51.js', 'utf8');
const rbq = require(
  '../src/ui/components/reply-bar-quote-title-ui51.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid quotes, malformed inputs
assert.strictEqual(rbq.replyBarQuoteTitle('hello team'),
  'Quoted message: hello team');
assert.strictEqual(rbq.replyBarQuoteTitle(' hello team '),
  'Quoted message: hello team');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(rbq.replyBarQuoteTitle(bad), '',
    'malformed quote must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'reply-bar-quote-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// quote span title, visible quote intact
assert(page.includes(
  "function rbqTitle(b){return typeof b=='string'" +
  "&&b.trim()?'Quoted message: '+b.trim():''}"),
  'PAGE rbqTitle must mirror the module');
assert(page.includes(
  "<span class=\"tc-reply-bar__quote\" title=\"'+esc(rbqTitle(m.b))" +
  "+'\">'+esc(m.b)+'</span>'"),
  'reply quote span must carry rbqTitle title beside its quote');
assert(!page.includes('.tc-reply-bar-quote-title'),
  'new visible reply-bar-quote-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-reply-bar-quote-title-ui51-ok');
