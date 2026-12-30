/* message-draft-title UI component
   (ui-33). Pure formatter: the
   message input value in, draft
   length title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-31/ui-32 titled
   the Name and owner-token
   inputs, but the message field
   itself showed nothing on
   hover, so an empty draft and
   a long one looked the same
   away from the count below.
   PAGE now puts this label only
   in the input title, refreshed
   on input: the visible field,
   CSS and layout are unchanged
   (owner #1566 design gate).
   The draft text itself is
   never echoed -- only its
   length is said, in words. */
(function (root) {
  'use strict';

  /* value: the message input
     value. Empty yields the
     no-draft label, one char
     the singular, more the
     plural; non-string yields
     no title at all. */
  function messageDraftTitle(value) {
    if (typeof value !== 'string') return '';
    if (!value) return 'No message draft';
    return 'Message draft: ' + value.length +
      (value.length === 1 ? ' character' : ' characters');
  }

  var api = { messageDraftTitle: messageDraftTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcMessageDraftTitleUi33 = api;
})(typeof window !== 'undefined' ? window : globalThis);
