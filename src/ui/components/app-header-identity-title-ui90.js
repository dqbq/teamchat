/* app-header-identity-title
   UI component (ui-90). Pure
   formatter: posting name and
   owner-token-set flag in,
   identity wrapper title out.
   No DOM, fetch, globals,
   colours or emoji. Why: ui-31
   titled the Name input and
   ui-32 the owner-token input,
   but the tc-app-header__
   identity wrapper holding
   both carried none, so hover
   in the gaps between label,
   name and token never spelled
   out the pair together. PAGE
   now puts this label only in
   the wrapper title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). The token
   value itself is never taken
   or echoed, only whether one
   is set; a malformed name or
   flag yields no title. */
(function (root) {
  'use strict';

  /* name: the Name input value,
     trimmed, blank named in
     words. tokenSet: boolean
     only, never the secret. */
  function appHeaderIdentityTitle(name, tokenSet) {
    if (typeof name !== 'string' ||
        typeof tokenSet !== 'boolean') return '';
    var trimmed = name.trim();
    return 'Identity: ' +
      (trimmed ? 'posting as ' + trimmed : 'no name set') +
      ', ' + (tokenSet ? 'owner token set'
        : 'no owner token set');
  }

  var api = { appHeaderIdentityTitle: appHeaderIdentityTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAppHeaderIdentityTitleUi90 = api;
})(typeof window !== 'undefined' ? window : globalThis);
