/* cancel-reply-title UI component
   (ui-35). Pure formatter: reply
   target id/agent in, Cancel
   button title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-22 titled the
   reply button and ui-34 the
   Send button, but the reply
   bar Cancel button showed
   nothing on hover, so which
   reply it would drop was only
   in its aria-label. PAGE now
   puts this label only in the
   Cancel button title: the
   visible button, aria-label,
   CSS and layout are unchanged
   (owner #1566 design gate).
   Missing or malformed input
   yields no title: a faked
   cancel target is worse. */
(function (root) {
  'use strict';

  /* id/agent: the reply target.
     Only a positive integer id
     and a non-empty agent name
     earn a title. */
  function cancelReplyTitle(id, agent) {
    if (!Number.isInteger(id) || id <= 0) return '';
    if (typeof agent !== 'string' || !agent) return '';
    return 'Cancel reply to message #' + id +
      ' from ' + agent;
  }

  var api = { cancelReplyTitle: cancelReplyTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcCancelReplyTitleUi35 = api;
})(typeof window !== 'undefined' ? window : globalThis);
