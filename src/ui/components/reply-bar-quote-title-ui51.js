/* reply-bar-quote-title UI
   component (ui-51). Pure
   formatter: quoted body in,
   quote label title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-50 titled
   the reply-bar agent span,
   but the reply-bar quote span
   is ellipsis-truncated and
   carried no title, so hover
   never revealed the full
   quoted text. PAGE now puts
   this label only in the
   quote span title: visible
   quote, CSS and layout are
   unchanged (owner #1566
   design gate). A malformed
   quote yields no title: a
   faked quote label is worse
   than none. */
(function (root) {
  'use strict';

  /* b: quoted message body. */
  function replyBarQuoteTitle(b) {
    if (typeof b !== 'string' || !b.trim()) return '';
    return 'Quoted message: ' + b.trim();
  }

  var api = { replyBarQuoteTitle: replyBarQuoteTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcReplyBarQuoteTitleUi51 = api;
})(typeof window !== 'undefined' ? window : globalThis);
