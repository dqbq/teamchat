/* message-body-title
   UI component (ui-68). Pure
   formatter: message body
   text in, body title out.
   No DOM, fetch, globals,
   colours or emoji. Why:
   the agent, id, time, quote
   and mention spans all
   carry titles, but the
   tc-msg__body paragraph
   itself carried none, so
   hover on the body never
   spelled out that this text
   is the message body, not
   the quoted body above it.
   PAGE now puts this label
   only in the body paragraph
   title: visible text, CSS
   and layout are unchanged
   (owner #1566 design
   gate). A malformed body
   yields no title: a faked
   message body is worse
   than none. */
(function (root) {
  'use strict';

  /* x: message body text. */
  function messageBodyTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Message body: ' + x.trim();
  }

  var api = { messageBodyTitle: messageBodyTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcMessageBodyTitleUi68 = api;
})(typeof window !== 'undefined' ? window : globalThis);
