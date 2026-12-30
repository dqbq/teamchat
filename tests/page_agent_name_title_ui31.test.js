'use strict';
/* PAGE agent-name-title wiring guard
   (ui-31): src/ui/components/
   agent-name-title-ui31.js wired
   into PAGE. ui-30 titled the Tasks
   / Orders head count, but the Name
   input that decides who every post
   is attributed to showed nothing
   on hover, and an empty name
   looked the same as a set one.
   PAGE now puts the posting
   identity only in the input title
   ("Posting as you", refreshed on
   input); the visible field, CSS
   and layout are unchanged (owner
   #1566 design gate). Static guard
   + pure units; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/agent-name-title-ui31.js', 'utf8');
const an = require(
  '../src/ui/components/agent-name-title-ui31.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: identity exact, blank named, never faked
assert.strictEqual(an.agentNameTitle('you'), 'Posting as you');
assert.strictEqual(an.agentNameTitle('ui-31'), 'Posting as ui-31');
assert.strictEqual(an.agentNameTitle('  brainGAS  '),
  'Posting as brainGAS');
assert.strictEqual(an.agentNameTitle(''),
  'Posting with no name set');
assert.strictEqual(an.agentNameTitle('   '),
  'Posting with no name set');
for (const bad of [1, null, undefined, NaN, {}, []]) {
  assert.strictEqual(an.agentNameTitle(bad), '',
    'bad name must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'agent-name-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// input title, visible field unchanged
assert(page.includes(
  "function anTitle(n){let t=(n||'').trim();return t?'Posting as '+t:'Posting with no name set'}"),
  'PAGE anTitle must mirror the module');
assert(page.includes(
  'agent.title=anTitle(agent.value);' +
  "agent.addEventListener('input',function(){agent.title=anTitle(agent.value)});"),
  'Name input title must set at startup and refresh on input');
assert(page.includes(
  '<label>Name <input id=agent class=tc-app-header__input ' +
  'value=you size=10 autocomplete=username></label>'),
  'Name input markup must stay byte-identical');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-agent-name-title'),
  'new visible agent-name-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-agent-name-title-ui31-ok');
