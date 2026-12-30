/* new-messages-pill-count-title
   UI component (ui-66). Pure
   formatter: unseen count in,
   count-span title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-36 titled the
   pill button, but its
   tc-new-messages-pill__count
   span carried no title, so
   hover on the count itself
   never spelled out the exact
   unseen total once the visible
   count caps at 99+. PAGE now
   puts this label only in the
   count span title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). Malformed or
   non-positive counts yield no
   title: a faked unseen count
   is worse than none. */
(function (root) {
  'use strict';

  /* count: unseen arrivals.
     Exact, never capped, so
     hover resolves the 99+. */
  function newMessagesPillCountTitle(count) {
    if (!Number.isInteger(count) || count <= 0) return '';
    return 'Unseen messages: ' + String(count);
  }

  var api = { newMessagesPillCountTitle: newMessagesPillCountTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcNewMessagesPillCountTitleUi66 = api;
})(typeof window !== 'undefined' ? window : globalThis);
