/* message-id-title UI
   component (ui-45). Pure
   formatter: message id in,
   id label title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-26 titled
   the message author span,
   but the neighbouring id
   span carried only the bare
   '#123', so hover never
   spelled out that the number
   is the message id used for
   replies. PAGE now puts this
   label only in the id span
   title: the visible '#123',
   CSS and layout are
   unchanged (owner #1566
   design gate). A malformed
   id yields no title: a faked
   id label is worse than
   none. */
(function (root) {
  'use strict';

  /* id: numeric message id. */
  function messageIdTitle(id) {
    if (typeof id !== 'number' || !isFinite(id) ||
        Math.floor(id) !== id || id <= 0) return '';
    return 'Message #' + id;
  }

  var api = { messageIdTitle: messageIdTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcMessageIdTitleUi45 = api;
})(typeof window !== 'undefined' ? window : globalThis);
