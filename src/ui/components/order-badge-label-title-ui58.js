/* order-badge-label-title
   UI component (ui-58). Pure
   formatter: badge label text
   in, label title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-57 titled
   the order-card label span,
   but the tc-badge__label span
   inside it carried no title,
   so hover on the badge text
   never spelled out that it is
   the order status badge, not
   the order label. PAGE now
   puts this label only in the
   badge label span title:
   visible text, CSS and layout
   unchanged (owner #1566
   design gate). A malformed
   label yields no title: a
   faked badge label is worse
   than none. */
(function (root) {
  'use strict';

  /* x: order badge label text. */
  function orderBadgeLabelTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Order badge label: ' + x.trim();
  }

  var api = { orderBadgeLabelTitle: orderBadgeLabelTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderBadgeLabelTitleUi58 = api;
})(typeof window !== 'undefined' ? window : globalThis);
