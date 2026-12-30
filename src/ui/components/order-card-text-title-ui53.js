/* order-card-text-title UI
   component (ui-53). Pure
   formatter: order text in,
   order text title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-39 titled
   the order card, ui-41 its
   badge, ui-42 its room and
   ui-43 its agent, but the
   order text paragraph carried
   no title, so hover never
   spelled out that the text
   is the owner order itself.
   PAGE now puts this label
   only in the text paragraph
   title: visible text, CSS
   and layout are unchanged
   (owner #1566 design gate).
   A malformed text yields no
   title: a faked order label
   is worse than none. */
(function (root) {
  'use strict';

  /* x: owner order text. */
  function orderCardTextTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Owner order text: ' + x.trim();
  }

  var api = { orderCardTextTitle: orderCardTextTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderCardTextTitleUi53 = api;
})(typeof window !== 'undefined' ? window : globalThis);
