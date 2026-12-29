'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/room-header.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

// ASCII only, no emoji in the design layer
assert(/^[\x00-\x7F]*$/.test(css), 'non-ASCII in room-header.css');
// token-only: no raw hex colours outside comments
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in room-header.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract for the staged room header
for (const cls of ['tc-room-header',
                   'tc-room-header__title',
                   'tc-room-header__meta',
                   'tc-room-header__actions']) {
  assert(css.includes('.' + cls), 'css missing .' + cls);
}

// header height from the component token, title clips in CSS
// only, meta wraps with tabular digits
assert(css.includes('min-height: var(--tc-header-h)'),
  'header-h token not used');
assert(css.includes('text-overflow: ellipsis'),
  'title ellipsis missing');
assert(css.includes('overflow-wrap: anywhere'), 'meta wrap missing');
assert(css.includes('font-variant-numeric: tabular-nums'),
  'tabular meta missing');

// actions are real tap targets, keyboard focus visible
assert(css.includes('min-height: var(--tc-tap-min)'), 'tap-min not used');
assert(css.includes('.tc-room-header__actions button:focus-visible'),
  'action focus-visible missing');
assert(css.includes('var(--tc-focus-ring)'), 'focus ring token not used');

// narrow, reduced-motion, forced-colors
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');

console.log('room-header-css-ok');
