'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/order-card.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const renderer =
  fs.readFileSync('src/ui/components/order-card.js', 'utf8');

// token-only: no raw hex colours outside comments in the design layer
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in order-card.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract matches the ui-01 renderer exactly, both ways
for (const cls of ['tc-order-card',
                   'tc-order-card__head',
                   'tc-order-card__label',
                   'tc-order-card__id',
                   'tc-order-card__text',
                   'tc-order-card__meta',
                   'tc-order-card__agent',
                   'tc-order-card__room',
                   'tc-order-card__jump']) {
  assert(css.includes('.' + cls), 'css missing .' + cls);
  assert(renderer.includes(cls), 'renderer missing ' + cls);
}

// owner-order signal: accent edge + received-status label chip,
// never colour alone (the label text itself says "Owner order")
assert(css.includes('border-inline-start: var(--tc-space-1) solid ' +
  'var(--tc-order-accent)'), 'order accent edge missing');
assert(css.includes('background: var(--tc-status-received-bg)'),
  'label received bg missing');
assert(css.includes('color: var(--tc-status-received-fg)'),
  'label received fg missing');
assert(renderer.includes('Owner order'), 'renderer label text missing');

// order text wraps in CSS only; meta names clip in CSS only, the
// aria-label keeps the full assignment text
assert(css.includes('overflow-wrap: anywhere'), 'text wrap missing');
assert(css.includes('text-overflow: ellipsis'), 'meta ellipsis missing');
assert(css.includes('font-variant-numeric: tabular-nums'),
  'tabular id missing');

// jump is a real tap target from the token, keyboard focus visible
assert(css.includes('min-height: var(--tc-tap-min)'), 'tap-min not used');
assert(css.includes('.tc-order-card__jump:focus-visible'),
  'jump focus-visible missing');
assert(css.includes('var(--tc-focus-ring)'), 'focus ring token not used');

// narrow, reduced-motion, forced-colors
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');

console.log('order-card-css-ok');
