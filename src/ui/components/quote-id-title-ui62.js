/* quote-id-title
   UI component (ui-62). Pure
   formatter: quoted message
   id in, id title out. No
   DOM, fetch, globals,
   colours or emoji. Why:
   ui-21 titled the quote as
   a whole, ui-60 its agent
   span and ui-61 its body
   span, but the unknown-
   quote fallback span
   tc-msg__quote-id carried
   no title, so hover on
   'reply to #123' never
   spelled out that the
   number is the quoted
   message id. PAGE now puts
   this label only in the
   quote id span title:
   visible text, CSS and
   layout unchanged (owner
   #1566 design gate). A
   malformed id yields no
   title: a faked quoted id
   is worse than none. */
(function (root) {
  'use strict';

  /* id: numeric quoted id. */
  function quoteIdTitle(id) {
    if (typeof id !== 'number' || !isFinite(id) ||
        Math.floor(id) !== id || id <= 0) return '';
    return 'Quoted message #' + id;
  }

  var api = { quoteIdTitle: quoteIdTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcQuoteIdTitleUi62 = api;
})(typeof window !== 'undefined' ? window : globalThis);
