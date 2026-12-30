/* order-card-title UI
   component (ui-39). Pure
   formatter: order text plus
   human status in, card title
   out. No DOM, fetch, globals,
   colours or emoji. Why: task
   rows carry title and
   aria-label, but the owner
   order card carried only
   aria-label, so hover never
   spelled out the order with
   its status. PAGE now puts
   this label only in the card
   title: the visible card,
   aria-label, CSS and layout
   are unchanged (owner #1566
   design gate). Malformed text
   yields no title: a faked
   order label is worse than
   none. */
(function (root) {
  'use strict';

  /* x: order text, s: human
     status label (badge text),
     either may be missing. */
  function orderCardTitle(x, s) {
    if (typeof x !== 'string' || !x) return '';
    return 'Owner order' +
      (typeof s === 'string' && s ? ' (' + s + ')' : '') +
      ': ' + x;
  }

  var api = { orderCardTitle: orderCardTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderCardTitleUi39 = api;
})(typeof window !== 'undefined' ? window : globalThis);
