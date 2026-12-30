/* order-card-label-title
   UI component (ui-57). Pure
   formatter: card label text
   in, label title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-56 titled
   the task panel empty span,
   but the tc-order-card__label
   span ("Owner order") carried
   no title, so hover never
   spelled out that this card
   is an owner order, not an
   engineer task. PAGE now puts
   this label only in the label
   span title: visible text,
   CSS and layout unchanged
   (owner #1566 design gate).
   A malformed label yields no
   title: a faked order label
   is worse than none. */
(function (root) {
  'use strict';

  /* x: order-card label text. */
  function orderCardLabelTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Order card label: ' + x.trim();
  }

  var api = { orderCardLabelTitle: orderCardLabelTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderCardLabelTitleUi57 = api;
})(typeof window !== 'undefined' ? window : globalThis);
