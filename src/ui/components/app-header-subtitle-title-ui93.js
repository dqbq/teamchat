/* app-header-subtitle-title
   UI component (ui-93). Pure
   formatter: subtitle and
   brand strings in, subtitle
   span title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-91 titled
   the brand h2 and ui-90 the
   identity wrapper, but the
   subtitle span
   tc-app-header__sub itself
   carried no title at all,
   so hover on the subtitle
   never spelled out that it
   is the brand subtitle.
   PAGE now puts this label
   only in the span title:
   visible text, CSS and
   layout are unchanged
   (owner #1566 design
   gate). A malformed or
   blank subtitle or brand
   yields no title. */
(function (root) {
  'use strict';

  /* sub/brand: the visible
     subtitle and heading
     text, trimmed. */
  function appHeaderSubtitleTitle(sub, brand) {
    if (typeof sub !== 'string' ||
        typeof brand !== 'string') return '';
    var s = sub.trim();
    var b = brand.trim();
    if (!s || !b) return '';
    return s + ' - ' + b + ' subtitle';
  }

  var api = { appHeaderSubtitleTitle: appHeaderSubtitleTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAppHeaderSubtitleTitleUi93 = api;
})(typeof window !== 'undefined' ? window : globalThis);
