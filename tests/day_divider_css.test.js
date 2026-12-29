'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/day-divider.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

// ASCII only, no emoji in the design layer
assert(/^[\x00-\x7F]*$/.test(css), 'non-ASCII in day-divider.css');
// token-only: no raw hex colours outside comments
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in day-divider.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract for the staged day divider, and nothing else:
// message body/meta/header keep their own slices
for (const cls of ['tc-day-divider', 'tc-day-divider__label']) {
  assert(bare.includes('.' + cls), 'css missing .' + cls);
}
for (const cls of ['tc-msg__body', 'tc-msg__head', 'tc-room-header']) {
  assert(!bare.includes('.' + cls),
    'day-divider css must not style .' + cls);
}
// non-interactive separator: no cursor or focus styling
assert(!bare.includes('cursor:'), 'divider must not set cursor');
assert(!bare.includes(':focus'), 'divider must not style focus');

// hairlines from the border token, label pill from badge tokens,
// tabular date digits, label clips in CSS only
assert(css.includes('border-top: 1px solid var(--tc-border)'),
  'hairline border token missing');
assert(css.includes('border-radius: var(--tc-badge-radius)'),
  'badge radius token not used');
assert(css.includes('font-variant-numeric: tabular-nums'),
  'tabular label missing');
assert(css.includes('text-overflow: ellipsis'),
  'label ellipsis missing');
assert(css.includes('color: var(--tc-text-muted)'), 'muted label missing');

// narrow, reduced-motion, forced-colors
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');
assert(css.includes('CanvasText'), 'forced-colors CanvasText missing');

console.log('day-divider-css-ok');
