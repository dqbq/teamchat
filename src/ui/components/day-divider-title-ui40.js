/* day-divider-title UI
   component (ui-40). Pure
   formatter: day label in,
   divider title out. No DOM,
   fetch, globals, colours or
   emoji. Why: the day divider
   carried role=separator and
   aria-label, but no title, so
   hover never spelled out that
   the messages below belong to
   that day. PAGE now puts this
   label only in the divider
   title: the visible label,
   aria-label, CSS and layout
   are unchanged (owner #1566
   design gate). Malformed text
   yields no title: a faked day
   label is worse than none. */
(function (root) {
  'use strict';

  /* x: day label (Today,
     Yesterday or locale date),
     may be missing. */
  function dayDividerTitle(x) {
    if (typeof x !== 'string' || !x) return '';
    return 'Messages from ' + x;
  }

  var api = { dayDividerTitle: dayDividerTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcDayDividerTitleUi40 = api;
})(typeof window !== 'undefined' ? window : globalThis);
