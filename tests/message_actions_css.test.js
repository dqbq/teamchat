'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/message-actions.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

// ASCII only, no emoji in the design layer
assert(/^[\x00-\x7F]*$/.test(css), 'non-ASCII in message-actions.css');
// token-only: no raw hex colours outside comments
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in message-actions.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract for the staged message action row
for (const cls of ['tc-msg__actions',
                   'tc-msg__action',
                   'tc-msg__action--reply']) {
  assert(css.includes('.' + cls), 'css missing .' + cls);
}

// actions are real tap targets, keyboard focus visible,
// hover/active states present, never hover-only reveal
assert(css.includes('min-height: var(--tc-tap-min)'), 'tap-min not used');
assert(css.includes('.tc-msg__action:focus-visible'),
  'action focus-visible missing');
assert(css.includes('var(--tc-focus-ring)'), 'focus ring token not used');
assert(css.includes('.tc-msg__action:hover'), 'hover state missing');
assert(!/opacity:\s*0[;\s}]/.test(bare), 'hover-only reveal not allowed');

// pressed and disabled states are DOM states, not paint only
assert(css.includes('.tc-msg__action[aria-pressed="true"]'),
  'aria-pressed state missing');
assert(css.includes('.tc-msg__action:disabled'), 'disabled state missing');
assert(css.includes('cursor: not-allowed'), 'disabled cursor missing');

// narrow, reduced-motion, forced-colors
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');

console.log('message-actions-css-ok');
