/* new-messages-pill-label-title
   UI component (ui-67). Pure
   formatter: unseen count in,
   label-span title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-36 titled the
   pill button and ui-66 its
   count span, but the
   tc-new-messages-pill__label
   span carried no title, so
   hover on the label itself
   never spelled out the jump
   action with the exact unseen
   total once the visible count
   caps at 99+. PAGE now puts
   this label only in the label
   span title: visible text, CSS
   and layout are unchanged
   (owner #1566 design gate).
   Malformed or non-positive
   counts yield no title: a
   faked unseen count is worse
   than none. */
(function (root) {
  'use strict';

  /* count: unseen arrivals.
     Exact, never capped, so
     hover resolves the 99+. */
  function newMessagesPillLabelTitle(count) {
    if (!Number.isInteger(count) || count <= 0) return '';
    return 'Jump to latest: ' + String(count) +
      (count === 1 ? ' unseen message' : ' unseen messages');
  }

  var api = { newMessagesPillLabelTitle: newMessagesPillLabelTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcNewMessagesPillLabelTitleUi67 = api;
})(typeof window !== 'undefined' ? window : globalThis);
