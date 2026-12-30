/* day-divider-label-title
   UI component (ui-59). Pure
   formatter: divider label
   text in, label title out.
   No DOM, fetch, globals,
   colours or emoji. Why:
   ui-40 titled the divider,
   but the tc-day-divider
   __label span inside it
   carried no title, so hover
   on the day text never
   spelled out that it is the
   divider label, not the
   divider itself. PAGE now
   puts this label only in the
   divider label span title:
   visible text, CSS and
   layout unchanged (owner
   #1566 design gate). A
   malformed label yields no
   title: a faked day label
   is worse than none. */
(function (root) {
  'use strict';

  /* x: day divider label text. */
  function dayDividerLabelTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Day divider label: ' + x.trim();
  }

  var api = { dayDividerLabelTitle: dayDividerLabelTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcDayDividerLabelTitleUi59 = api;
})(typeof window !== 'undefined' ? window : globalThis);
