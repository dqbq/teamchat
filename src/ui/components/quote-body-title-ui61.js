/* quote-body-title
   UI component (ui-61). Pure
   formatter: quoted body
   text in, body title out.
   No DOM, fetch, globals,
   colours or emoji. Why:
   ui-21 titled the quote as
   a whole and ui-60 titled
   its agent span, but the
   tc-msg__quote-body span
   inside it carried no
   title, so hover on the
   truncated quoted text
   never spelled out that it
   is the quoted body, not
   the message body. PAGE
   now puts this body only
   in the quote body span
   title: visible text, CSS
   and layout unchanged
   (owner #1566 design
   gate). A malformed body
   yields no title: a faked
   quoted body is worse
   than none. */
(function (root) {
  'use strict';

  /* x: quoted body text. */
  function quoteBodyTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Quoted body: ' + x.trim();
  }

  var api = { quoteBodyTitle: quoteBodyTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcQuoteBodyTitleUi61 = api;
})(typeof window !== 'undefined' ? window : globalThis);
