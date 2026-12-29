'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/layout.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

// token-only: no raw hex colours in layout layer
assert(!/#[0-9a-fA-F]{3,8}\b/.test(css), 'raw hex in layout.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}
// flexible grid that cannot be forced wider by long content
assert(css.includes('minmax(0, 1fr)'), 'chat column must be minmax(0,1fr)');
assert(css.includes('min-width: 0'), 'min-width:0 guard missing');
assert(css.includes('overflow-wrap: anywhere'), 'long-word wrap missing');
// mobile chat-first
assert(/@media \(max-width: 900px\)/.test(css), 'mobile breakpoint missing');
assert(css.includes('order: -1'), 'chat-first order missing');
// tap targets from token, not magic numbers
assert(css.includes('var(--tc-tap-min)'), 'tap-min token not used');
console.log('layout-css-ok');
