'use strict';
const assert = require('assert');
const { renderReplyBar } = require('../src/ui/components/reply-bar.js');

// valid target: id, agent, quote, cancel button
let h = renderReplyBar({ id: 42, agent: 'design-11', body: 'composer done' });
assert(h.includes('tc-reply-bar'), h);
assert(h.includes('data-reply-to="42"'), h);
assert(h.includes('Replying to #42'), h);
assert(h.includes('>design-11<'), h);
assert(h.includes('>composer done<'), h);
assert(h.includes('data-action="cancel-reply"'), h);
assert(h.includes('aria-label="Cancel reply to message 42 from design-11"'), h);
assert(!h.includes('style='), h); // tokens only, no inline style

// no valid target renders nothing (caller renders unconditionally)
assert.strictEqual(renderReplyBar({}), '');
assert.strictEqual(renderReplyBar({ id: 0, agent: 'x' }), '');
assert.strictEqual(renderReplyBar({ id: -1 }), '');
assert.strictEqual(renderReplyBar({ id: 'nope' }), '');
assert.strictEqual(renderReplyBar(), '');

// missing agent/body still render a usable bar
h = renderReplyBar({ id: 7 });
assert(h.includes('>unknown<'), h);
assert(!h.includes('tc-reply-bar__quote'), h);

// escaping: agent and body are user text, never raw HTML
h = renderReplyBar({ id: 9, agent: '<script>', body: '<b>x</b> & "y"' });
assert(!h.includes('<script>'), h);
assert(!h.includes('<b>x</b>'), h);
assert(h.includes('&lt;b&gt;x&lt;/b&gt; &amp; &quot;y&quot;'), h);

console.log('reply-bar-ok');
