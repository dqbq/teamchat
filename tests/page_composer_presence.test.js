'use strict';
/* PAGE composer-presence wiring guard (ui-16):
   src/ui/components/composer-presence.js wired into
   PAGE updateCount() + send() success, interaction
   half of the owner #1566 / brainGAS #1573 premium
   main-screen proof piece (design-22 owns visuals).
   Send used to look ready with an empty draft and
   clicking it did nothing; a successful click-send
   dropped keyboard focus when Send disabled
   mid-flight. Now updateCount() mirrors one named
   presence state (empty/ready/over/sending) onto
   the composer row as data-state for the visual
   layer, Send is enabled only when ready, and
   success returns focus to the composer when the
   sent room is still on screen. Whitespace stays
   ready (ui-08); reduced-motion/forced-colors
   stay with the existing composer rules asserted
   below. Static guard + pure-module units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/composer-presence.js', 'utf8');
const presence = require('../src/ui/components/composer-presence.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: one state, Send only when ready
assert.deepStrictEqual(
  presence.decideComposerPresence({ value: '' }),
  { state: 'empty', sendDisabled: true, ariaBusy: false });
assert.deepStrictEqual(
  presence.decideComposerPresence({ value: 'hi' }),
  { state: 'ready', sendDisabled: false, ariaBusy: false });
assert.deepStrictEqual(
  presence.decideComposerPresence({ value: 'hi', over: true }),
  { state: 'over', sendDisabled: true, ariaBusy: false });
assert.deepStrictEqual(
  presence.decideComposerPresence(
    { value: 'hi', over: true, sending: true }),
  { state: 'sending', sendDisabled: true, ariaBusy: true },
  'sending must win over over');
// whitespace stays sendable (ui-08); unknown never ready
assert.strictEqual(
  presence.decideComposerPresence({ value: '  ' }).state, 'ready');
for (const opts of [{}, { value: 7 }, null, undefined]) {
  assert.strictEqual(
    presence.decideComposerPresence(opts).state, 'empty',
    'unknown composer state must not look ready');
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'composer-presence module must stay ASCII, no emoji');

// PAGE wiring mirrors the module over real state:
// updateCount owns data-state + disabled + aria-busy
assert(page.includes(
  "let state=sending?'sending':over?'over':" +
  "body.value?'ready':'empty';" +
  "document.querySelector('.tc-composer').dataset.state=state;" +
  "btn.disabled=state!='ready';"),
  'updateCount must mirror presence state and gate Send on ready');
assert(page.includes(
  "if(sending)btn.setAttribute('aria-busy','true');" +
  "else btn.removeAttribute('aria-busy');return !over}"),
  'aria-busy only while sending; over verdict unchanged');
// success returns focus to the composer, sent room only,
// so click-send keeps the keyboard flow alive
assert(page.includes(
  'if(room==sentRoom){forceScroll=1;body.focus()}' +
  'load();loadTasks();loadRooms()}'),
  'send success must refocus composer in the sent room');
// static markup fakes no presence state; the state
// exists only from live updateCount() at startup
assert(!page.includes('tc-composer" data-state') &&
       !page.includes("tc-composer' data-state"),
  'data-state must come from live composer state only');

// existing motion/forced-colors composer rules intact:
// disabled Send is the empty-state visual, focus ring
// and forced-colors Highlight survive this slice
for (const rule of [
  '.tc-composer-send:disabled{color:var(--tc-text-muted);',
  '@media(prefers-reduced-motion:reduce){.tc-composer-send{transition:none}}',
  '.tc-composer-send:disabled{color:GrayText;border-color:GrayText}',
  '.tc-composer:focus-within{outline:2px solid var(--tc-focus-ring);',
]) {
  assert(page.includes(rule), 'composer rule lost: ' + rule);
}

// prior wiring intact: Enter, count, drafts, polling
assert(page.includes(
  "body.addEventListener('keydown',e=>{if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()})"),
  'Enter-to-send behaviour changed');
assert(page.includes('let drafts=Object.create(null);'),
  'ui-07 per-room draft map must stay intact');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-composer-presence-ok');
