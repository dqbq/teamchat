/* reply-title UI component (ui-22).
   Pure formatter: agent/body in, reply
   button title out. No DOM, fetch,
   globals, colours or emoji.
   Why: ui-21 gave the quote strip the
   full quoted text in title/aria-label,
   but the reply button itself only names
   the message id and agent -- a hover
   showed nothing, so on a long message
   there was no way to confirm what you
   are about to reply to without reading
   back. PAGE now puts this label only
   in the reply button title ("Reply to
   <agent>: <full body>"): the existing
   aria-label, visible "reply" text, CSS
   and layout are unchanged (owner #1566
   design gate). Missing or malformed
   input yields no title: a faked reply
   target would be worse than none. */
(function (root) {
  'use strict';

  /* agent/body: strings from the message
     being replied to. Returns the full
     title, or '' when either is absent
     or not a string. */
  function replyTitle(agent, body) {
    if (typeof agent !== 'string' || !agent) return '';
    if (typeof body !== 'string' || !body) return '';
    return 'Reply to ' + agent + ': ' + body;
  }

  var api = { replyTitle: replyTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcReplyTitleUi22 = api;
})(typeof window !== 'undefined' ? window : globalThis);
