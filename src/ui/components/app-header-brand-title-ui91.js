/* app-header-brand-title
   UI component (ui-91). Pure
   formatter: brand and
   subtitle strings in, brand
   heading title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-90 titled
   the identity wrapper and
   ui-31/ui-32 its inputs,
   but the brand h2
   tc-app-header__title and
   its subtitle span carried
   no title at all, so hover
   on the brand never spelled
   brand and subtitle
   together. PAGE now puts
   this label only in the h2
   title: visible text, CSS
   and layout are unchanged
   (owner #1566 design
   gate). A malformed or
   blank brand or subtitle
   yields no title. */
(function (root) {
  'use strict';

  /* brand/sub: the visible
     heading and subtitle
     text, trimmed. */
  function appHeaderBrandTitle(brand, sub) {
    if (typeof brand !== 'string' ||
        typeof sub !== 'string') return '';
    var b = brand.trim();
    var s = sub.trim();
    if (!b || !s) return '';
    return b + ': ' + s;
  }

  var api = { appHeaderBrandTitle: appHeaderBrandTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAppHeaderBrandTitleUi91 = api;
})(typeof window !== 'undefined' ? window : globalThis);
