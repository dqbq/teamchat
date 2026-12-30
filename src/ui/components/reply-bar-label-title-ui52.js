/* reply-bar-label-title UI
   component (ui-52). Pure
   formatter: message id in,
   reply label title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-50 titled
   the reply-bar agent span and
   ui-51 the quote span, but the
   reply-bar label span carried
   no title, so hover never
   spelled out which message
   the reply targets. PAGE now
   puts this label only in the
   label span title: visible
   label, CSS and layout are
   unchanged (owner #1566
   design gate). A malformed
   id yields no title: a faked
   reply target is worse than
   none. */
(function (root) {
  'use strict';

  /* id: replied-to message id. */
  function replyBarLabelTitle(id) {
    if (!Number.isInteger(id) || id <= 0) return '';
    return 'Replying to message #' + id;
  }

  var api = { replyBarLabelTitle: replyBarLabelTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcReplyBarLabelTitleUi52 = api;
})(typeof window !== 'undefined' ? window : globalThis);
