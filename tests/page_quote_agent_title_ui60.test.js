'use strict';
/* PAGE quote-agent-title
   wiring guard (ui-60):
   src/ui/components/quote-
   agent-title-ui60.js wired
   into PAGE. ui-21 titled
   the quote as a whole, but
   the tc-msg__quote-agent
   span inside it carried
   no title, so hover on the
   quoted name never spelled
   out that it is the quoted
   agent, not the message
   author. PAGE now puts the
   name only in the quote
   agent span title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/quote-agent-title-ui60.js', 'utf8');
const qqa = require(
  '../src/ui/components/quote-agent-title-ui60.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid name, malformed inputs
assert.strictEqual(qqa.quoteAgentTitle('ui-59'),
  'Quoted agent: ui-59');
assert.strictEqual(qqa.quoteAgentTitle(' brainGAS '),
  'Quoted agent: brainGAS');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(qqa.quoteAgentTitle(bad), '',
    'malformed name must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'quote-agent-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, name only in the
// quote agent span title, visible text intact
assert(page.includes(
  "function qqaTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Quoted agent: '+x.trim():''}"),
  'PAGE qqaTitle must mirror the module');
assert(page.includes(
  '<span class="tc-msg__quote-agent" title="' +
  "'+esc(qqaTitle(msgMap[m.rid].a))+'\">'+" +
  "esc(msgMap[m.rid].a)+':</span>"),
  'quote agent span must carry qqaTitle title beside its text');
assert(!page.includes('.tc-msg__quote-agent-title'),
  'new visible quote-agent-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-quote-agent-title-ui60-ok');
