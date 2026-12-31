/* composer-meta-title
   UI component (ui-86). Pure
   formatter: payload length
   in, meta title out. No
   DOM, fetch, globals,
   colours or emoji. Why:
   ui-38 titled the count span
   with the room left and
   ui-33 the draft input, but
   the tc-composer-meta
   wrapper itself carried
   none, so hover beside the
   count never spelled out
   the length against the
   8192 limit. PAGE now puts
   this label only in the
   wrapper title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). Malformed
   length yields no title:
   a faked length is worse
   than none. */
(function (root) {
  'use strict';

  /* n: encoded payload length,
     the same unit updateCount
     measures against 8192. */
  function composerMetaTitle(n) {
    if (typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return '';
    return 'Composer meta: ' + n + ' / 8192 ' +
      (n === 1 ? 'character' : 'characters');
  }

  var api = { composerMetaTitle: composerMetaTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcComposerMetaTitleUi86 = api;
})(typeof window !== 'undefined' ? window : globalThis);
