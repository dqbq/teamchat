/* keyboard-shortcuts UI component (ui-02).
   Pure decision: key event facts in, action name out.
   No DOM, fetch, globals, colours or emoji.
   Why: replying focuses the composer, but cancelling
   a reply meant reaching for the Cancel button with
   the mouse, and returning to the composer after
   reading the log meant tabbing past every room,
   agent and task control. Two keys cover both:
   Escape cancels an active reply, and '/' jumps to
   the composer from anywhere that is not already a
   text field. Nothing here hijacks the browser:
   modifier chords, IME composition and typing in a
   field (other than Escape in the composer itself)
   are always left alone, and Escape with no reply
   active does nothing instead of inventing a state. */
(function (root) {
  'use strict';

  /* opts: {key, replyTo, editable, inComposer,
     composing, repeat, ctrlKey, metaKey, altKey}.
     Returns 'cancel-reply', 'focus-composer' or null.
     editable means the event target is an input,
     textarea, select or contentEditable element;
     inComposer narrows that to the message input,
     the one field Escape may act from. */
  function actionFor(opts) {
    opts = opts || {};
    if (opts.composing) return null;
    if (opts.ctrlKey || opts.metaKey || opts.altKey) return null;
    if (opts.key === 'Escape') {
      var replyTo = Math.floor(Number(opts.replyTo));
      if (!isFinite(replyTo) || replyTo <= 0) return null;
      if (opts.editable && !opts.inComposer) return null;
      return 'cancel-reply';
    }
    if (opts.key === '/') {
      if (opts.editable || opts.repeat) return null;
      return 'focus-composer';
    }
    return null;
  }

  var api = { actionFor: actionFor };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcKeyboardShortcuts = api;
})(typeof window !== 'undefined' ? window : globalThis);
