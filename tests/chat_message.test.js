'use strict';
const assert = require('assert');
const { renderChatMessage } = require('../src/ui/components/chat-message.js');
const { renderStatusBadge } = require('../src/ui/components/status-badge.js');

// basic message: agent, id, body, reply button
let h = renderChatMessage({ id: 7, agent: 'design-05', body: 'hello' });
assert(h.includes('id=\"msg-7\"'), h);
assert(h.includes('>design-05<'), h);
assert(h.includes('>#7<'), h);
assert(h.includes('>hello<'), h);
assert(h.includes('data-reply=\"7\"'), h);
assert(!h.includes('tc-msg--owner'), h);
assert(!h.includes('style='), h); // tokens only, no inline style

// owner + order classes, badge composed from status-badge component
h = renderChatMessage({ id: 8, agent: 'you', body: 'push koro', isOwner: true,
  isOrder: true, badgeHtml: renderStatusBadge({ status: 'working' }) });
assert(h.includes('tc-msg--owner'), h);
assert(h.includes('tc-msg--order'), h);
assert(h.includes('tc-badge--working'), h);

// reply quote: id, quoted agent/body, jump target
h = renderChatMessage({ id: 9, agent: 'ui-01', body: 'done', replyTo: 8,
  quote: { agent: 'you', body: 'push koro' } });
assert(h.includes('data-reply-to=\"8\"'), h);
assert(h.includes('tc-msg__quote'), h);
assert(h.includes('>push koro<'), h);

// escaping: agent, body and quote are user text, never raw HTML
h = renderChatMessage({ id: 10, agent: '<script>', body: '<b>x</b> & \"y\"',
  replyTo: 9, quote: { agent: '<ui>', body: \"<i>q</i>\" } });
assert(!h.includes('<script>'), h);
assert(!h.includes('<b>x</b>'), h);
assert(h.includes('&lt;b&gt;x&lt;/b&gt; &amp; &quot;y&quot;'), h);
assert(!h.includes('<i>q</i>'), h);

// invalid ids render without anchors, not broken markup
h = renderChatMessage({ id: -3, agent: '', body: 'x', replyTo: 'nope' });
assert(!h.includes('data-id'), h);
assert(!h.includes('data-reply'), h);
assert(h.includes('>unknown<'), h);

console.log('chat-message-ok');
