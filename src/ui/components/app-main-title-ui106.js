/* app-main-title
   UI component (ui-106). Pure
   formatter: brand and
   section list strings in,
   app main wrapper title
   out. No DOM, fetch,
   globals, colours or
   emoji. Why: ui-104 titled
   the header wrapper and
   the room, message and
   task pieces inside main
   carry their own titles,
   but the main wrapper
   itself carried no title
   at all, so hover in the
   gaps between its three
   columns never spelled
   out the app main
   together. PAGE now puts
   this label only in the
   main title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). A malformed
   or blank brand or section
   list yields no title. */
(function (root) {
  'use strict';

  /* brand/sections: the app
     name and its column
     list, trimmed. */
  function appMainTitle(brand, sections) {
    if (typeof brand !== 'string' ||
        typeof sections !== 'string') return '';
    var b = brand.trim();
    var s = sections.trim();
    if (!b || !s) return '';
    return 'App main: ' + b + ' - ' + s;
  }

  var api = { appMainTitle: appMainTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAppMainTitleUi106 = api;
})(typeof window !== 'undefined' ? window : globalThis);
