'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/composer-reply.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const renderer = fs.readFileSync('src/ui/components/composer.js', 'utf8');
const composerCss = fs.readFileSync('src/design/composer.css', 'utf8');

// ASCII only, no emoji in the design layer
assert(/^[\x00-\x7F]*$/.test(css), 'non-ASCII in composer-reply.css');
// token-only: no raw hex colours outside comments
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in composer-reply.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract matches the renderer exactly, both ways:
// renderer emits the classes, this file styles them, and
// composer.css does not already define them (no duplicate).
for (const cls of ['tc-composer-reply', 'tc-composer-reply-clear']) {
  assert(renderer.includes(cls), 'renderer missing ' + cls);
  assert(css.includes('.' + cls), 'css missing .' + cls);
  assert(!composerCss.includes('.' + cls),
    'composer.css already styles .' + cls);
}

// strip takes its own full-width line only when present,
// reply id digits do not jitter, text wraps not truncates
assert(css.includes('.tc-composer:has(> .tc-composer-reply)'),
  'scoped wrap rule missing');
assert(css.includes('flex: 1 1 100%'), 'full-width strip missing');
assert(css.includes('font-variant-numeric: tabular-nums'),
  'tabular reply id missing');
assert(css.includes('overflow-wrap: anywhere'), 'strip wrap missing');

// clear is a real tap target, keyboard focus visible
assert(css.includes('min-height: var(--tc-tap-min)'), 'tap-min not used');
assert(css.includes('min-width: var(--tc-tap-min)'),
  'tap-min width not used');
assert(css.includes('.tc-composer-reply-clear:focus-visible'),
  'clear focus-visible missing');
assert(css.includes('var(--tc-focus-ring)'), 'focus ring token not used');

// narrow, reduced-motion, forced-colors
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');

console.log('composer-reply-css-ok');
