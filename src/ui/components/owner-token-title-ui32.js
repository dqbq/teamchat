/* owner-token-title UI component
   (ui-32). Pure formatter: the
   owner-token input value in,
   set-or-not title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-31 titled the
   Name input with the posting
   identity, but the password
   field beside it showed nothing
   on hover, so a set token and
   an empty one looked the same
   until a post was refused. PAGE
   now puts this label only in
   the input title, refreshed on
   input: the visible field, CSS
   and layout are unchanged
   (owner #1566 design gate).
   The value itself is never
   echoed -- a title must not
   leak the secret it describes;
   only whether one is present
   is said, in words. */
(function (root) {
  'use strict';

  /* value: the owner-token input
     value. Any non-empty string
     is set (never trimmed or
     echoed); empty yields the
     no-token label, non-string
     yields no title at all. */
  function ownerTokenTitle(value) {
    if (typeof value !== 'string') return '';
    return value ? 'Owner token set'
      : 'No owner token set';
  }

  var api = { ownerTokenTitle: ownerTokenTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOwnerTokenTitleUi32 = api;
})(typeof window !== 'undefined' ? window : globalThis);
