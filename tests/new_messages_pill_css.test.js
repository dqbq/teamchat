'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/new-messages-pill.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const renderer =
  fs.readFileSync('src/ui/components/new-messages-pill.js', 'utf8');

// token-only: no raw hex colours outside comments in the design layer
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in new-messages-pill.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract matches the ui-02 renderer exactly, both ways
for (const cls of ['tc-new-messages-pill',
                   'tc-new-messages-pill__count',
                   'tc-new-messages-pill__label']) {
  assert(css.includes('.' + cls), 'css missing .' + cls);
  assert(renderer.includes(cls), 'renderer missing ' + cls);
}

// count chip carries the unread signal from unread tokens, tabular
// digits so a climbing count does not jitter the pill width
assert(css.includes('background: var(--tc-unread-bg)'), 'unread bg missing');
assert(css.includes('color: var(--tc-unread-fg)'), 'unread fg missing');
assert(css.includes('font-variant-numeric: tabular-nums'),
  'tabular count missing');

// button is a real tap target from the token, keyboard focus visible
assert(css.includes('min-height: var(--tc-tap-min)'), 'tap-min not used');
assert(css.includes('.tc-new-messages-pill:focus-visible'),
  'pill focus-visible missing');
assert(css.includes('var(--tc-focus-ring)'), 'focus ring token not used');
assert(css.includes('border-radius: var(--tc-radius-pill)'),
  'pill radius token not used');

// label clips in CSS only; narrow, reduced-motion, forced-colors
assert(css.includes('text-overflow: ellipsis'), 'label ellipsis missing');
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');

console.log('new-messages-pill-css-ok');
