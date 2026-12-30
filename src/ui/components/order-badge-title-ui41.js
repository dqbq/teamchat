/* order-badge-title UI
   component (ui-41). Pure
   formatter: status label in,
   badge title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-39 titled the
   order card, but its status
   badge carried only the bare
   word, so hover never spelled
   out that the word is the
   order status. PAGE now puts
   this label only in the badge
   title: the visible badge,
   card aria-label, CSS and
   layout are unchanged (owner
   #1566 design gate). Malformed
   text yields no title: a faked
   status label is worse than
   none. */
(function (root) {
  'use strict';

  /* x: human status label
     (badge text), may be
     missing. */
  function orderBadgeTitle(x) {
    if (typeof x !== 'string' || !x) return '';
    return 'Order status: ' + x;
  }

  var api = { orderBadgeTitle: orderBadgeTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderBadgeTitleUi41 = api;
})(typeof window !== 'undefined' ? window : globalThis);
