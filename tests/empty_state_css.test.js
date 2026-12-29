'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/empty-state.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const renderer = fs.readFileSync('src/design/empty-state.js', 'utf8');

// token-only: no raw hex colours outside comments in the design layer
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in empty-state.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract matches the design-02 renderer exactly, both ways
for (const cls of ['tc-empty-state', 'tc-empty-state--empty',
                   'tc-empty-state--loading', 'tc-empty-state--error',
                   'tc-empty-state__icon', 'tc-empty-state__icon--spin',
                   'tc-empty-state__title', 'tc-empty-state__body',
                   'tc-empty-state__action']) {
  assert(css.includes('.' + cls), 'css missing .' + cls);
  // renderer builds --{kind} and __icon--spin dynamically; check stems
  const stem = cls.replace(/--(empty|loading|error)$/, '--');
  assert(renderer.includes(stem), 'renderer missing ' + stem);
}

// spinner rotates in CSS only, and reduced-motion stops it
assert(css.includes('@keyframes tc-empty-state-spin'), 'spin keyframes missing');
assert(/\.tc-empty-state__icon--spin\s*\{[^}]*animation:/.test(css),
  'spin animation missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(/prefers-reduced-motion[\s\S]*animation: none/.test(css),
  'reduced-motion does not stop spinner');

// action is a real tap target from the token, keyboard focus visible
assert(css.includes('min-height: var(--tc-tap-min)'), 'tap-min not used');
assert(css.includes('.tc-empty-state__action:focus-visible'),
  'action focus-visible missing');
assert(css.includes('var(--tc-focus-ring)'), 'focus ring token not used');

// kind tint from tokens, narrow wrap, forced-colors
assert(css.includes('var(--tc-accent)'), 'loading accent token not used');
assert(css.includes('var(--tc-order-accent)'), 'error accent token not used');
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('forced-colors'), 'forced-colors missing');

console.log('empty-state-css-ok');
