'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/message-meta.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const renderer =
  fs.readFileSync('src/ui/components/chat-message.js', 'utf8');

// token-only: no raw hex colours outside comments in the design layer
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in message-meta.css');
// zero emoji / non-ASCII in the stylesheet
assert(/^[\x00-\x7F]*$/.test(css), 'non-ASCII in message-meta.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// meta class contract matches the renderer exactly, both ways
for (const cls of ['tc-msg__head',
                   'tc-msg__agent',
                   'tc-msg__id',
                   'tc-msg--owner',
                   'tc-msg--order']) {
  assert(bare.includes('.' + cls), 'css missing .' + cls);
  assert(renderer.includes(cls), 'renderer missing ' + cls);
}
// meta only: body, quote and reply keep their own slices
for (const cls of ['tc-msg__body', 'tc-msg__quote', 'tc-msg__reply']) {
  assert(!bare.includes('.' + cls), 'meta css must not style .' + cls);
}

// agent clips in CSS only, id digits do not jitter, owner/order
// accents reinforce words and badges, never carry meaning alone
assert(css.includes('text-overflow: ellipsis'), 'agent ellipsis missing');
assert(css.includes('font-variant-numeric: tabular-nums'),
  'tabular id missing');
assert(css.includes('color: var(--tc-owner-accent)'),
  'owner accent missing');
assert(css.includes('color: var(--tc-order-accent)'),
  'order accent missing');
assert(css.includes('color: var(--tc-text-muted)'), 'muted id missing');

// narrow, reduced-motion, forced-colors layers present
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');
assert(css.includes('CanvasText'), 'forced-colors CanvasText missing');

console.log('message-meta-css-ok');
