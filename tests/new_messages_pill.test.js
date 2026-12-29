'use strict';
const assert = require('assert');
const {
  isNearBottom, decideScroll, formatCount, renderNewMessagesPill
} = require('../src/ui/components/new-messages-pill.js');

// Near-bottom detection: at bottom, within threshold, scrolled up.
assert.strictEqual(isNearBottom({ scrollTop: 900, clientHeight: 100, scrollHeight: 1000 }), true);
assert.strictEqual(isNearBottom({ scrollTop: 800, clientHeight: 100, scrollHeight: 1000 }), true);
assert.strictEqual(isNearBottom({ scrollTop: 100, clientHeight: 100, scrollHeight: 1000 }), false);
// Content shorter than viewport counts as bottom.
assert.strictEqual(isNearBottom({ scrollTop: 0, clientHeight: 800, scrollHeight: 500 }), true);
// Custom threshold honoured; garbage metrics never throw.
assert.strictEqual(isNearBottom({ scrollTop: 0, clientHeight: 100, scrollHeight: 1000, threshold: 2000 }), true);
assert.strictEqual(isNearBottom({}), true);
assert.strictEqual(isNearBottom(null), true);

// Scroll decision: none / own message / near bottom / scrolled up.
assert.strictEqual(decideScroll({ newCount: 0, scrollTop: 0, clientHeight: 100, scrollHeight: 1000 }), 'none');
assert.strictEqual(decideScroll({ newCount: -3 }), 'none');
assert.strictEqual(decideScroll({ newCount: 1, ownMessage: true, scrollTop: 0, clientHeight: 100, scrollHeight: 1000 }), 'autoscroll');
assert.strictEqual(decideScroll({ newCount: 2, scrollTop: 900, clientHeight: 100, scrollHeight: 1000 }), 'autoscroll');
assert.strictEqual(decideScroll({ newCount: 2, scrollTop: 0, clientHeight: 100, scrollHeight: 1000 }), 'pill');

// Count formatting with 99+ cap.
assert.strictEqual(formatCount(0), '');
assert.strictEqual(formatCount(1), '1');
assert.strictEqual(formatCount(99), '99');
assert.strictEqual(formatCount(100), '99+');
assert.strictEqual(formatCount('bogus'), '');

// Pill renderer: hidden at zero, singular/plural, cap, no inline style.
assert.strictEqual(renderNewMessagesPill({ count: 0 }), '');
assert.strictEqual(renderNewMessagesPill({}), '');
const one = renderNewMessagesPill({ count: 1 });
assert(one.includes('tc-new-messages-pill'), one);
assert(one.includes('>1<'), one);
assert(one.includes('new message'), one);
assert(!one.includes('new messages'), one);
assert(one.includes('type="button"'), one);
assert(one.includes('data-action="scroll-to-latest"'), one);
assert(one.includes('aria-live="polite"'), one);
assert(!one.includes('style='), one);
const many = renderNewMessagesPill({ count: 250 });
assert(many.includes('>99+<'), many);
assert(many.includes('new messages'), many);
assert(many.includes('aria-label="99+ new messages, jump to latest"'), many);
console.log('new-messages-pill-ok');
