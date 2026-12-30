'use strict';
/* PAGE focus-scroll wiring guard (design-17, opinion 1396):
   src/design/focus-scroll.css wired into PAGE. Focus
   rings draw 2px outline at 2px offset, but #log and
   .tc-room-list had no scroll-padding, so focus
   scrolling could clip the ring at the scrollport
   edge. Both regions now reserve --tc-space-2 of
   scroll padding. Token-only, no markup, behaviour or
   polling change; no animation. Static guard; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/focus-scroll.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, token-only, no animation, no emoji
for (const sel of ['#log, .tc-room-list {',
                   'scroll-padding: var(--tc-space-2);']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged focus-scroll.css must carry no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'focus-scroll module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'focus-scroll module must carry no emoji');
// padding must exceed the 2px outline + 2px offset it protects
assert(page.includes(':focus-visible{outline:2px solid ' +
  'var(--tc-focus-ring);outline-offset:2px}'),
  'global focus ring geometry changed; recheck scroll padding');

// PAGE wires the exact rule, once, after contrast, inside <style>
const rule = '#log,.tc-room-list{scroll-padding:var(--tc-space-2)}';
assert(page.includes(rule), 'PAGE CSS missing focus-scroll rule');
assert(page.split(rule).length === 2,
  'PAGE CSS duplicated focus-scroll rule');
assert(page.indexOf(rule) >
       page.indexOf('@media screen and (prefers-contrast:more)'),
  'focus-scroll rule must follow the contrast layer');
assert(page.indexOf(rule) < page.indexOf('</style>'),
  'focus-scroll rule must stay inside the style block');
const block = page.slice(page.indexOf(rule));
assert(!/#[0-9a-fA-F]{3,8}\b/.test(block.slice(0, block.indexOf('</style>'))),
  'design-17 PAGE block must not add raw hex');
// scroll regions themselves stay scrollable, overscroll contained
assert(page.includes('#log{overscroll-behavior:contain}'),
  'log scroll-chaining layer lost');
assert(page.includes('.tc-room-list{display:flex'),
  'room list scroll region lost');

// the token used is a real tokens.css token, defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
assert(tokens.includes('--tc-space-2:'),
  'token not in tokens.css: --tc-space-2');
assert(root[1].includes('--tc-space-2:'),
  'token used but not defined in PAGE: --tc-space-2');

// markup untouched: skip link first, composer and log pinned
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');
assert(page.includes('<div id=log>'), 'pinned #log markup lost');

console.log('page-focus-scroll-ok');
