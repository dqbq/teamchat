'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/reply-context.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const renderer = fs.readFileSync('src/ui/components/reply-bar.js', 'utf8');

// token-only: no raw hex colours outside comments in the design layer
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in reply-context.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract matches the design-05 renderer exactly, both ways
for (const cls of ['tc-reply-bar', 'tc-reply-bar__label',
                   'tc-reply-bar__agent', 'tc-reply-bar__quote',
                   'tc-reply-bar__cancel']) {
  assert(css.includes('.' + cls), 'css missing .' + cls);
  assert(renderer.includes(cls), 'renderer missing ' + cls);
}

// quote clips in CSS only: flex can shrink it, ellipsis marks the cut
assert(css.includes('min-width: 0'), 'min-width:0 guard missing');
assert(css.includes('text-overflow: ellipsis'), 'ellipsis clip missing');
assert(css.includes('white-space: nowrap'), 'single-line quote missing');

// cancel is a real tap target from the token, keyboard focus visible
assert(css.includes('min-height: var(--tc-tap-min)'), 'tap-min not used');
assert(css.includes('.tc-reply-bar__cancel:focus-visible'),
  'cancel focus-visible missing');
assert(css.includes('var(--tc-focus-ring)'), 'focus ring token not used');

// narrow screens wrap the quote to its own line; motion/colour modes
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('flex-basis: 100%'), 'quote full-width wrap missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');

console.log('reply-context-css-ok');
