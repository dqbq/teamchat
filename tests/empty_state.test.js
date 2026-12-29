'use strict';
const assert = require('assert');
const fs = require('fs');
const { normalizeEmptyStateKind, renderEmptyState } =
  require('../src/design/empty-state.js');

// kind normalisation: aliases fold, unknown is null
assert.strictEqual(normalizeEmptyStateKind('empty'), 'empty');
assert.strictEqual(normalizeEmptyStateKind(' Pending '), 'loading');
assert.strictEqual(normalizeEmptyStateKind('FAILED'), 'error');
assert.strictEqual(normalizeEmptyStateKind('nope'), null);
assert.strictEqual(normalizeEmptyStateKind(null), null);

// empty: defaults, status role, custom icon, no action without opts
let h = renderEmptyState({ kind: 'empty' });
assert(h.includes('tc-empty-state--empty'), h);
assert(h.includes('role="status"'), h);
assert(h.includes('aria-live="polite"'), h);
assert(h.includes('data-state="empty"'), h);
assert(h.includes('>Nothing here yet<'), h);
assert(h.includes('<svg'), h);
assert(!h.includes('aria-busy'), h);
assert(!h.includes('<button'), h);
assert(!h.includes('style='), h); // tokens only, no inline style

// loading: busy announced, spinner class for CSS/reduced-motion control
h = renderEmptyState({ kind: 'loading', title: 'Loading messages' });
assert(h.includes('tc-empty-state--loading'), h);
assert(h.includes('aria-busy="true"'), h);
assert(h.includes('tc-empty-state__icon--spin'), h);
assert(h.includes('>Loading messages<'), h);

// error: alert role, assertive, retry action button
h = renderEmptyState({ kind: 'error', action: 'retry-load', actionLabel: 'Retry' });
assert(h.includes('role="alert"'), h);
assert(h.includes('aria-live="assertive"'), h);
assert(h.includes('data-action="retry-load"'), h);
assert(h.includes('>Retry<'), h);
assert(!h.includes('aria-busy'), h);

// unknown/missing kind renders nothing (content exists, caller is free)
assert.strictEqual(renderEmptyState({}), '');
assert.strictEqual(renderEmptyState({ kind: 'weird' }), '');
assert.strictEqual(renderEmptyState(), '');

// action needs identifier-safe name AND label, else no button at all
h = renderEmptyState({ kind: 'empty', action: 'x" onclick="evil()', actionLabel: 'Go' });
assert(!h.includes('<button'), h);
assert(!h.includes('onclick'), h);
h = renderEmptyState({ kind: 'empty', action: 'refresh' });
assert(!h.includes('<button'), h);

// escaping: title/body/label are user text, never raw HTML
h = renderEmptyState({ kind: 'empty', title: '<script>', body: '<b>x</b> & "y"',
  action: 'go', actionLabel: '<i>Go</i>' });
assert(!h.includes('<script>'), h);
assert(!h.includes('<b>x</b>'), h);
assert(h.includes('&lt;b&gt;x&lt;/b&gt; &amp; &quot;y&quot;'), h);
assert(h.includes('&lt;i&gt;Go&lt;/i&gt;'), h);

// source contract: pure renderer, no fetch/DOM/raw colour/emoji hooks
const src = fs.readFileSync(__dirname + '/../src/design/empty-state.js', 'utf8')
  .replace(/\/\*[\s\S]*?\*\//g, ''); // comments may cite issue ids like #538
assert(!/fetch\s*\(|document\.|#[0-9a-fA-F]{3,8}\b/.test(src), 'impure or raw colour');

console.log('empty-state-ok');
