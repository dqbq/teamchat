/* app-header-title
   UI component (ui-104). Pure
   formatter: brand and
   subtitle strings in, app
   header wrapper title out.
   No DOM, fetch, globals,
   colours or emoji. Why:
   ui-91 titled the brand h2,
   ui-93 the subtitle span
   and ui-90 the identity
   wrapper, but the header
   wrapper itself carried no
   title at all, so hover in
   the gaps between brand,
   subtitle and identity
   never spelled out the app
   header together. PAGE now
   puts this label only in
   the header title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). A malformed
   or blank brand or subtitle
   yields no title. */
(function (root) {
  'use strict';

  /* brand/sub: the visible
     heading and subtitle
     text, trimmed. */
  function appHeaderTitle(brand, sub) {
    if (typeof brand !== 'string' ||
        typeof sub !== 'string') return '';
    var b = brand.trim();
    var s = sub.trim();
    if (!b || !s) return '';
    return 'App header: ' + b + ' - ' + s;
  }

  var api = { appHeaderTitle: appHeaderTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAppHeaderTitleUi104 = api;
})(typeof window !== 'undefined' ? window : globalThis);
