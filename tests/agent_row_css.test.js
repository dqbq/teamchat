'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/agent-row.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const renderer =
  fs.readFileSync('src/ui/components/agent-row.js', 'utf8');

// token-only: no raw hex colours outside comments in the design layer
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in agent-row.css');
// zero emoji / non-ASCII in the stylesheet
assert(/^[\x00-\x7F]*$/.test(css), 'non-ASCII in agent-row.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// element class contract matches the renderer exactly, both ways
for (const cls of ['tc-agent-row',
                   'tc-agent-row__name',
                   'tc-agent-row__role',
                   'tc-agent-row__status',
                   'tc-agent-row__last']) {
  assert(css.includes('.' + cls), 'css missing .' + cls);
  assert(renderer.includes(cls), 'renderer missing ' + cls);
}
// status modifiers: renderer builds 'tc-agent-row--' + status, so
// pin the prefix and each status word there, and an explicit rule
// per modifier here (design-05 lesson: no comment-only classes)
assert(renderer.includes("tc-agent-row--' + status"),
  'renderer modifier prefix changed');
for (const status of ['working', 'waiting', 'asking']) {
  assert(renderer.includes(status + ':'), 'renderer missing ' + status);
  assert(bare.includes('.tc-agent-row--' + status),
    'css missing explicit .tc-agent-row--' + status);
}

// row height comes from the reserved component token, name clips
// in CSS only, last-active digits do not jitter
assert(css.includes('min-height: var(--tc-agent-row-h)'),
  'agent-row-h token not used');
assert(css.includes('text-overflow: ellipsis'), 'name ellipsis missing');
assert(css.includes('font-variant-numeric: tabular-nums'),
  'tabular last-active missing');

// status mapping: working blue, asking amber attention, waiting
// neutral — colour is never the only signal, label text stays
assert(css.includes('color: var(--tc-status-working-fg)'),
  'working fg missing');
assert(css.includes('background: var(--tc-status-working-bg)'),
  'working bg missing');
assert(css.includes('color: var(--tc-status-received-fg)'),
  'asking fg missing');
assert(css.includes('background: var(--tc-status-received-bg)'),
  'asking bg missing');
assert(css.includes('border-radius: var(--tc-badge-radius)'),
  'badge radius token not used for status chip');

// narrow, reduced-motion, forced-colors layers present
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');

console.log('agent-row-css-ok');
