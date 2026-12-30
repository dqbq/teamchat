/* reply-bar-agent-title UI
   component (ui-50). Pure
   formatter: reply agent in,
   agent label title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-22 titled
   the reply button and ui-35
   the cancel-reply button, but
   the reply-bar agent span
   itself carried only the
   bare agent name, so hover
   on the name never spelled
   out that it is the agent
   being replied to. PAGE now
   puts this label only in the
   agent span title: visible
   agent, CSS and layout are
   unchanged (owner #1566
   design gate). A malformed
   agent yields no title: a
   faked agent label is worse
   than none. */
(function (root) {
  'use strict';

  /* a: reply agent name. */
  function replyBarAgentTitle(a) {
    if (typeof a !== 'string' || !a.trim()) return '';
    return 'Reply agent: ' + a.trim();
  }

  var api = { replyBarAgentTitle: replyBarAgentTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcReplyBarAgentTitleUi50 = api;
})(typeof window !== 'undefined' ? window : globalThis);
