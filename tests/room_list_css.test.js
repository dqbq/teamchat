'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/room-list.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

// ASCII only, no emoji in the design layer
assert(/^[\x00-\x7F]*$/.test(css), 'non-ASCII in room-list.css');
// token-only: no raw hex colours outside comments
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in room-list.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract for the staged room-list container, and
// nothing else: rows, chat header and page grid keep their
// own slices
for (const cls of ['tc-room-list', 'tc-room-list__head',
                   'tc-room-list__title', 'tc-room-list__count',
                   'tc-room-list__items']) {
  assert(bare.includes('.' + cls), 'css missing .' + cls);
}
for (const cls of ['tc-room-row', 'tc-room-header', 'tc-layout',
                   'tc-day-divider', 'tc-composer-reply']) {
  assert(!bare.includes('.' + cls),
    'room-list css must not style .' + cls);
}
// scroll region, not a control: no cursor of its own, but a
// focus ring for keyboard scrolling
assert(!bare.includes('cursor:'), 'room list must not set cursor');
assert(bare.includes('.tc-room-list:focus-visible'),
  'scroll-region focus ring missing');
assert(css.includes('outline: 2px solid var(--tc-accent)'),
  'focus ring accent token missing');

// container scrolls without chaining to the page, rows stack
// tight, title clips in CSS only, count is a tabular badge
assert(css.includes('overflow-y: auto'), 'list scroll missing');
assert(css.includes('overscroll-behavior: contain'),
  'overscroll containment missing');
assert(css.includes('scrollbar-gutter: stable'),
  'stable scrollbar gutter missing');
assert(css.includes('list-style: none'), 'items list reset missing');
assert(css.includes('text-overflow: ellipsis'),
  'title ellipsis missing');
assert(css.includes('border-radius: var(--tc-badge-radius)'),
  'badge radius token not used');
assert(css.includes('font-variant-numeric: tabular-nums'),
  'tabular count missing');
assert(css.includes('color: var(--tc-text-muted)'),
  'muted heading missing');

// narrow, reduced-motion, forced-colors
assert(/@media \(max-width: 560px\)/.test(css),
  'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'),
  'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');
assert(css.includes('CanvasText'), 'forced-colors CanvasText missing');

console.log('room-list-css-ok');
