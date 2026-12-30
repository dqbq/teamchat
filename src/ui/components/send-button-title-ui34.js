/* send-button-title UI component
   (ui-34). Pure formatter: the
   composer presence state in,
   Send button title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-31/ui-32/ui-33
   titled the Name, owner-token
   and message inputs, but the
   Send button itself showed
   nothing on hover, so a disabled
   Send gave no reason in words
   -- empty draft and over-cap
   looked the same on the button.
   PAGE now puts this label only
   in the button title, refreshed
   on input: the visible button,
   CSS and layout are unchanged
   (owner #1566 design gate).
   The draft and token are never
   echoed -- only the readiness
   state is said, in words. */
(function (root) {
  'use strict';

  /* state: the composer presence
     state from updateCount().
     Ready, empty and over each
     get their label; anything
     else yields no title at all,
     so a faked readiness is never
     claimed. */
  function sendButtonTitle(state) {
    if (state === 'ready') return 'Send message';
    if (state === 'over') return 'Message too long to send';
    if (state === 'empty') return 'Write a message to send';
    return '';
  }

  var api = { sendButtonTitle: sendButtonTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcSendButtonTitleUi34 = api;
})(typeof window !== 'undefined' ? window : globalThis);
