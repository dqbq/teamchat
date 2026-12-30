/* order-card-head-title
   UI component (ui-73). Pure
   formatter: label/status in,
   head title out. No DOM,
   fetch, globals, colours
   or emoji. Why: ui-57
   titled the label span and
   ui-41 its status badge,
   but the tc-order-card__head
   header wrapper itself
   carried none, so hover
   between those pieces never
   spelled out the order
   header together. PAGE now
   puts this label only in
   the header title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). Malformed
   input yields no title: a
   faked order header is
   worse than none. */
(function (root) {
  'use strict';

  /* label: order label text,
     required. status: badge
     text when present;
     absent or malformed
     status is omitted,
     never faked. */
  function orderCardHeadTitle(label, status) {
    if (typeof label !== 'string' || !label.trim()) return '';
    if (typeof status !== 'string' || !status.trim())
      return 'Order header: ' + label.trim();
    return 'Order header: ' + label.trim() +
      ' (' + status.trim() + ')';
  }

  var api = { orderCardHeadTitle: orderCardHeadTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderCardHeadTitleUi73 = api;
})(typeof window !== 'undefined' ? window : globalThis);
