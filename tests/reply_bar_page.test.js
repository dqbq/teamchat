'use strict';
/* design-05: PAGE reply-bar wiring must mirror the pure component
   contract (src/ui/components/reply-bar.js) so the live page and the
   component cannot drift: same classes, role, data hooks, aria-label,
   escaping, and cancel behaviour. Static guard only; CI is the judge. */
const assert = require('assert');
const fs = require('fs');
const { renderReplyBar } = require('../src/ui/components/reply-bar.js');

// PAGE source with C string escapes normalised (\" -> ")
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const component = renderReplyBar({ id: 42, agent: 'design-11', body: 'composer done' });

// every class the component emits must exist in PAGE markup or CSS
for (const cls of ['tc-reply-bar', 'tc-reply-bar__label', 'tc-reply-bar__agent',
                   'tc-reply-bar__quote', 'tc-reply-bar__cancel']) {
  assert(component.includes(cls), 'component missing ' + cls);
  assert(page.includes(cls), 'PAGE missing component class ' + cls);
}

// setReply renders the component contract, not the old inline text
assert(page.includes('role="status"'), 'reply bar role=status missing');
assert(page.includes('data-reply-to="'), 'data-reply-to hook missing');
assert(page.includes('Replying to #'), 'replying-to label missing');
assert(page.includes('data-action="cancel-reply"'), 'cancel data-action missing');
assert(page.includes('aria-label="Cancel reply to message '), 'cancel aria-label missing');
assert(!page.includes("replybar.innerHTML='reply to #"), 'old inline reply bar still present');

// user text stays escaped in PAGE wiring (agent and quoted body)
assert(page.includes("esc(a)"), 'agent not escaped in reply bar');
assert(page.includes('esc(m.b)'), 'quoted body not escaped in reply bar');

// quote is clipped by CSS, not truncated in JS (component contract)
assert(page.includes('.tc-reply-bar__quote{'), 'quote CSS missing');
assert(page.includes('text-overflow:ellipsis'), 'quote ellipsis clip missing');
assert(!page.includes('m.b.slice(0,60)'), 'quote still JS-truncated');

// behaviour unchanged: cancel clears, send still posts reply_to
assert(page.includes("function clearReply(){replyTo=0;replybar.innerHTML='';updateCount()}"),
  'clearReply must reset replyTo and empty the bar');
assert(page.includes('reply_to:replyTo'), 'send must still post reply_to');
assert(page.includes('onclick="clearReply()"'), 'cancel must call clearReply');

// cancel tap target + visible focus (design-09 accessibility)
assert(page.includes('.tc-reply-bar__cancel{'), 'cancel CSS missing');
assert(page.includes('min-height:44px'), 'cancel 44px tap target missing');
assert(page.includes('.tc-reply-bar__cancel:focus-visible'), 'cancel focus style missing');

console.log('reply-bar-page-ok');
