'use strict';
/* PAGE empty-state wiring guard (design-05): empty-state.css
   (design-05 staged, renderer design-02) wired into the PAGE
   message log in teamserver.c, following ui-02/design-08/07/
   10/01/11/09/04, ui-01, design-03/06 pattern. Log starts in
   the loading state; load() renders the empty state when a
   room has no messages. Adaptations pinned: --error and
   __action were staged here and are wired by design-10
   (page_empty_state_error.test.js owns that contract), and
   the renderer role/aria-live is
   NOT carried over because the log re-renders wholesale
   every 3s and a live region would re-announce on every
   poll; aria-busy marks loading only. Side panels keep the
   compact .empty span. Static guard; CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/empty-state.css', 'utf8');
const renderer = fs.readFileSync('src/design/empty-state.js', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract + renderer still exist; PAGE wires the
// loading/empty subset of it
for (const cls of ['tc-empty-state', 'tc-empty-state--empty',
                   'tc-empty-state--loading', 'tc-empty-state__icon',
                   'tc-empty-state__icon--spin',
                   'tc-empty-state__title', 'tc-empty-state__body']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
  assert(page.includes('.' + cls), 'PAGE CSS missing .' + cls);
  assert(page.includes(cls), 'PAGE markup missing ' + cls);
}
for (const sel of [
  '.tc-empty-state{display:flex;flex-direction:column;' +
    'align-items:center;gap:var(--tc-space-2);max-width:42ch',
  '.tc-empty-state--loading .tc-empty-state__icon{color:var(--tc-accent)}',
  '.tc-empty-state__icon--spin{animation:tc-empty-state-spin ' +
    'var(--tc-motion-pulse) linear infinite;transform-origin:center}',
  '@keyframes tc-empty-state-spin{to{transform:rotate(360deg)}}',
  '.tc-empty-state__title{margin:0;color:var(--tc-text);' +
    'font-size:var(--tc-font-size-lg);font-weight:700',
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// every token the wired rules use is a real tokens.css token
// and defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'),
    'PAGE uses token not in tokens.css: ' + m[1]);
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
}
// spinner stops under reduced motion; forced-colors present
assert(page.includes('@media(prefers-reduced-motion:reduce)' +
  '{.tc-empty-state__icon--spin{animation:none}}'),
  'reduced-motion spinner stop missing');
assert(page.includes('.tc-empty-state--loading .tc-empty-state__icon' +
  '{color:CanvasText}'), 'forced-colors empty-state missing');
assert(page.includes('@media(max-width:560px){.tc-empty-state' +
  '{max-width:100%;padding:var(--tc-space-6) var(--tc-space-3)}}'),
  'narrow empty-state rule missing');

// loading markup is the log's initial content, busy-marked,
// icon paths copied from the pure renderer
assert(page.includes("<div id=log><div class='tc-empty-state " +
  "tc-empty-state--loading' data-state=loading aria-busy=true>"),
  'log initial loading state missing');
assert(page.includes("d='M20.5 12a8.5 8.5 0 0 0-8.5-8.5'") &&
       renderer.includes('M20.5 12a8.5 8.5 0 0 0-8.5-8.5'),
  'loading icon path not the renderer path');
assert(page.includes('<p class=tc-empty-state__title>' +
  'Loading messages</p>'), 'loading title missing');

// empty markup replaces the old span only as load()'s
// no-messages fallback; words first, icon decorative
assert(page.includes(`||'<div class="tc-empty-state ` +
  `tc-empty-state--empty" data-state="empty">`),
  'empty-state fallback missing');
assert(page.includes('d="M3 10h6l1.5 2h3L15 10h6"') &&
       renderer.includes('M3 10h6l1.5 2h3L15 10h6'),
  'empty icon path not the renderer path');
assert(page.includes('<p class="tc-empty-state__title">' +
  'No messages yet</p>'), 'empty title missing');
assert(!page.includes('<span class=empty>no messages</span>'),
  'old no-messages span still rendered');

// adaptations stay honest: error/action wired by design-10
// only with a real failure signal + retry handler (pinned
// in page_empty_state_error.test.js), no live region on a
// wholesale 3s re-render, side panels compact
assert(page.includes('tc-empty-state--error') &&
       page.includes('return r.ok?t:null'),
  'error state present without txt() failure signal');
assert(page.includes('tc-empty-state__action') &&
       page.includes('data-action="retry-load"'),
  'empty-state action present without retry handler');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered log');
assert(page.includes('<span class=empty>no rooms api yet</span>') &&
       page.includes('<span class=empty>no agents api yet</span>'),
  'side-panel compact empty spans lost');

// behaviour identical: endpoints and prior wiring intact
assert(page.includes(`txt('/api/messages?room='`),
  'messages endpoint changed');
assert(page.includes('<div class="tc-day-divider"'),
  'day-divider wiring lost');
assert(page.includes('tc-badge--'), 'badge wiring lost');

console.log('page-empty-state-ok');
