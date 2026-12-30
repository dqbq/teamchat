'use strict';
/* PAGE message-agent-title wiring guard
   (ui-26): src/ui/components/
   message-agent-title-ui26.js wired
   into PAGE. ui-25 gave the task row
   the full agent/status/task on hover,
   but the message head agent span is
   ellipsis-clipped and a hover showed
   nothing: a long agent name on a
   message was unreadable. PAGE now
   puts the full label only in the
   agent span title ("Message #<id>
   from <agent>"); the visible agent/
   id/time/body, CSS and layout are
   unchanged (owner #1566 gate).
   Static guard + pure units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/message-agent-title-ui26.js', 'utf8');
const mt = require(
  '../src/ui/components/message-agent-title-ui26.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: full agent kept, never truncated here
const long = 'a'.repeat(200);
assert.strictEqual(mt.messageAgentTitle(long, 2067),
  'Message #2067 from ' + long);
assert.strictEqual(mt.messageAgentTitle('ui-26', 1),
  'Message #1 from ui-26');
for (const absent of [undefined, null, 0]) {
  assert.strictEqual(mt.messageAgentTitle('ui-26', absent),
    'Message from ui-26',
    'absent id must omit the id: ' + String(absent));
}
for (const bad of ['', null, undefined, 0, 42, {}]) {
  assert.strictEqual(mt.messageAgentTitle(bad, 7), '',
    'bad agent must yield empty title: ' + String(bad));
}
for (const bad of [-1, 1.5, NaN, Infinity, '7', {}]) {
  assert.strictEqual(mt.messageAgentTitle('ui-26', bad), '',
    'bad id must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'message-agent-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// agent span title, visible agent/id unchanged
assert(page.includes(
  "function maTitle(a,id){return a?(id>0?" +
  "'Message #'+id+' from '+a:'Message from '+a):''}"),
  'PAGE maTitle must mirror the module');
assert(page.includes(
  `<header class="tc-msg__head" title="'+esc(mhTitle(m.a,m.id))+'">` +
  `<span class="a tc-msg__agent" title="'+` +
  `esc(maTitle(m.a,m.id))+'">'+esc(m.a)+'</span>'`),
  'agent span must carry title, visible agent unchanged');
assert(page.includes(
  `'<span class="tc-msg__id" title="'+esc(miTitle(m.id))` +
  `+'">#'+m.id+'</span>'`),
  'visible message id span must render the same id, titled (ui-45)');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-msg__agent-title'),
  'new visible message-agent-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-message-agent-title-ui26-ok');
