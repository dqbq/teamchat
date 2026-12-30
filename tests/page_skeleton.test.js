'use strict';
/* PAGE skeleton wiring guard (design-12):
   design10-skeleton.css (design-10 staged) wired into the
   PAGE message log in teamserver.c, following the prior
   staged-slice pattern. Initial markup and skeletonHtml()
   pair the existing loading words (aria-busy on the
   loading state) with three aria-hidden skeleton rows
   reserving message space, so first load and room switch
   never show a blank log or the previous room under the
   new title. Adaptations pinned: flex:0 0 auto so rows
   do not shrink inside the #log flex column; load() shows
   the skeleton only when the log does not yet hold this
   room and is not already loading/error, so same-room 3s
   polls never flicker and a shown error keeps its Retry
   button and keyboard focus (design-10 rule); showing the
   skeleton clears msgMap so a failed switch renders the
   error state instead of claiming the old room's
   messages; no aria-live (wholesale re-render reason),
   skeleton hidden from assistive tech so fake content is
   never announced. Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/design10-skeleton.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract still exists, PAGE wires every class
for (const cls of ['tc-skeleton', 'tc-skeleton__bar',
                   'tc-skeleton__bar--author',
                   'tc-skeleton__bar--line',
                   'tc-skeleton__bar--line-short']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
  assert(page.includes('.' + cls), 'PAGE CSS missing .' + cls);
  assert(page.includes(cls), 'PAGE markup missing ' + cls);
}

// PAGE style wires the staged selectors, token-only
for (const sel of [
  '.tc-skeleton{display:flex;flex:0 0 auto;flex-direction:column;' +
    'gap:var(--tc-space-2);' +
    'padding:var(--tc-space-3) var(--tc-space-4);' +
    'background:var(--tc-surface-raised);' +
    'border:1px solid var(--tc-border);' +
    'border-radius:var(--tc-radius-md)}',
  '.tc-skeleton__bar{height:var(--tc-space-3);' +
    'border-radius:var(--tc-radius-pill);' +
    'background:var(--tc-border);opacity:.55;' +
    'animation:tc-skeleton-pulse var(--tc-motion-pulse) ' +
    'ease-in-out infinite}',
  '.tc-skeleton__bar--author{width:28%;max-width:160px}',
  '.tc-skeleton__bar--line{width:100%}',
  '.tc-skeleton__bar--line-short{width:62%}',
  '@keyframes tc-skeleton-pulse{0%,100%{opacity:.35}50%{opacity:.7}}',
  '@media(prefers-reduced-motion:reduce)' +
    '{.tc-skeleton__bar{animation:none;opacity:.55}}',
  '@media(forced-colors:active){.tc-skeleton{border-color:currentColor}' +
    '.tc-skeleton__bar{background:currentColor;animation:none}}',
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// every token the wired rules use is a real tokens.css token
// and defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-space-2', '--tc-space-3', '--tc-space-4',
                   '--tc-surface-raised', '--tc-border',
                   '--tc-radius-md', '--tc-radius-pill',
                   '--tc-motion-pulse']) {
  assert(tokens.includes(tok + ':'),
    'token not in tokens.css: ' + tok);
  assert(root[1].includes(tok + ':'),
    'token used but not defined in PAGE: ' + tok);
}

// initial markup: loading words first, then three
// aria-hidden skeleton rows inside #log
assert(page.includes("<div id=log><div class='tc-empty-state " +
  "tc-empty-state--loading' data-state=loading aria-busy=true>"),
  'log initial loading state missing');
assert(page.includes('<p class=tc-empty-state__title>' +
  'Loading messages</p>'), 'loading words missing');
const initial = page.slice(page.indexOf('<div id=log>'),
                           page.indexOf('<div id=newpill>'));
assert.strictEqual(
  (initial.match(/class=tc-skeleton aria-hidden=true/g) || []).length, 3,
  'initial markup must carry three aria-hidden skeleton rows');
assert(initial.indexOf('Loading messages') <
       initial.indexOf('class=tc-skeleton'),
  'loading words must precede skeleton rows');

// skeletonHtml() renders the same pairing for room switch:
// loading words + busy state, three hidden rows, no live region
assert(page.includes('function skeletonHtml(){'),
  'skeletonHtml helper missing');
assert(page.includes(
  '\'<div class="tc-skeleton" aria-hidden="true">' +
  '<div class="tc-skeleton__bar tc-skeleton__bar--author"></div>' +
  '<div class="tc-skeleton__bar tc-skeleton__bar--line"></div>' +
  '<div class="tc-skeleton__bar ' +
  'tc-skeleton__bar--line-short"></div></div>\''),
  'skeleton row markup missing');
assert(page.includes(
  'data-state="loading" aria-busy="true">'),
  'skeleton loading state must be busy-marked');
assert(page.includes('</p></div>\'+bar+bar+bar}'),
  'skeletonHtml must render three rows');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered log');

// load() shows the skeleton only for a room the log does
// not yet hold, never over a loading or error state, and
// clears the old room's msgMap with it; the check runs
// before the fetch so the switch is honest immediately
const hook = 'if(logRoom!=room&&' +
  "!log.querySelector('[data-state=loading]')&&" +
  "!log.querySelector('[data-state=error]'))" +
  '{msgMap={};log.innerHTML=skeletonHtml()}';
assert(page.includes(hook), 'load() skeleton hook missing');
assert(page.indexOf(hook) <
       page.indexOf("txt('/api/messages?room='"),
  'skeleton must show before the messages fetch');
// error path still renders after a failed switch: msgMap
// cleared above, so the no-messages condition can fire
assert(page.includes(
  'if((logRoom!=room||!Object.keys(msgMap).length)&&' +
  "!log.querySelector('[data-state=error]'))"),
  'error-state condition changed');
// same-room polls keep rendering messages, not skeletons:
// the hook is gated on logRoom, set only on a good load
assert(page.includes('pillRoom=room;logRoom=room;msgMap={};'),
  'logRoom must still be set on successful load');

console.log('page-skeleton-ok');
