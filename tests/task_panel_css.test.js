'use strict';
const assert = require('assert');
const fs = require('fs');
const css = fs.readFileSync('src/design/task-panel.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

// ASCII only, no emoji in the design layer
assert(/^[\x00-\x7F]*$/.test(css), 'non-ASCII in task-panel.css');
// token-only: no raw hex colours outside comments
const bare = css.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(bare), 'raw hex in task-panel.css');
// every var(--tc-*) used must be defined in tokens.css
for (const m of css.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(tokens.includes(m[1] + ':'), 'undefined token ' + m[1]);
}

// class contract for the staged task panel shell, and nothing
// else: rows keep task-row/order-card, composer/day keep theirs
for (const cls of ['tc-task-panel', 'tc-task-panel__section',
                   'tc-task-panel__section--orders',
                   'tc-task-panel__head', 'tc-task-panel__title',
                   'tc-task-panel__count', 'tc-task-panel__list',
                   'tc-task-panel__empty']) {
  assert(bare.includes('.' + cls), 'css missing .' + cls);
}
for (const cls of ['tc-task-row', 'tc-order-card',
                   'tc-composer-reply', 'tc-day-divider']) {
  assert(!bare.includes('.' + cls),
    'task-panel css must not style .' + cls);
}

// orders section distinct by edge width, not colour alone;
// count pill from badge tokens with tabular digits
assert(css.includes('border-inline-start: 3px solid var(--tc-order-accent)'),
  'orders edge missing');
assert(css.includes('border-radius: var(--tc-badge-radius)'),
  'badge radius token not used');
assert(css.includes('font-variant-numeric: tabular-nums'),
  'tabular count missing');
assert(css.includes('text-overflow: ellipsis'),
  'title ellipsis missing');
assert(css.includes('list-style: none'), 'list reset missing');

// narrow, reduced-motion, forced-colors
assert(/@media \(max-width: 560px\)/.test(css), 'narrow breakpoint missing');
assert(css.includes('prefers-reduced-motion'), 'reduced-motion missing');
assert(css.includes('forced-colors'), 'forced-colors missing');
assert(css.includes('CanvasText'), 'forced-colors CanvasText missing');

console.log('task-panel-css-ok');
