'use strict';
/* PAGE reply-bar-agent-title
   wiring guard (ui-50):
   src/ui/components/reply-
   bar-agent-title-ui50.js
   wired into PAGE. ui-22
   titled the reply button
   and ui-35 the cancel-reply
   button, but the reply-bar
   agent span carried only
   the bare agent name, so
   hover on the name never
   spelled out that it is the
   agent being replied to.
   PAGE now puts the label
   only in the agent span
   title; visible agent, CSS
   and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/reply-bar-agent-title-ui50.js', 'utf8');
const rba = require(
  '../src/ui/components/reply-bar-agent-title-ui50.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid agents, malformed inputs
assert.strictEqual(rba.replyBarAgentTitle('ui-50'),
  'Reply agent: ui-50');
assert.strictEqual(rba.replyBarAgentTitle(' brainGAS '),
  'Reply agent: brainGAS');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(rba.replyBarAgentTitle(bad), '',
    'malformed agent must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'reply-bar-agent-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// agent span title, visible agent intact
assert(page.includes(
  "function rbaTitle(a){return typeof a=='string'" +
  "&&a.trim()?'Reply agent: '+a.trim():''}"),
  'PAGE rbaTitle must mirror the module');
assert(page.includes(
  "<span class=\"tc-reply-bar__agent\" title=\"'+esc(rbaTitle(a))" +
  "+'\">'+esc(a)+'</span>'"),
  'reply agent span must carry rbaTitle title beside its agent');
assert(!page.includes('.tc-reply-bar-agent-title'),
  'new visible reply-bar-agent-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-reply-bar-agent-title-ui50-ok');
