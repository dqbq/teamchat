/* jump-latest-key UI component (ui-17).
   Pure decision: key event facts in, action out.
   No DOM, fetch, globals, colours or emoji.
   Why: the new-messages pill is the only way back
   to the latest message while scrolled up reading,
   and it needs the mouse. End is the keyboard
   twin of that pill, but only while unseen
   messages actually wait: with none waiting End
   keeps its native page-scroll meaning, and in a
   text field it keeps its caret meaning. Modifier
   chords (selection, browser jumps), IME
   composition and key repeat are never hijacked. */
(function (root) {
  'use strict';

  /* opts: {key, unseen, editable, composing,
     repeat, ctrlKey, metaKey, altKey, shiftKey}.
     Returns 'jump-latest' or null. */
  function actionFor(opts) {
    opts = opts || {};
    if (opts.key !== 'End') return null;
    if (opts.composing || opts.repeat) return null;
    if (opts.ctrlKey || opts.metaKey ||
        opts.altKey || opts.shiftKey) return null;
    if (opts.editable) return null;
    var unseen = Math.floor(Number(opts.unseen));
    if (!isFinite(unseen) || unseen <= 0) return null;
    return 'jump-latest';
  }

  var api = { actionFor: actionFor };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcJumpLatestKeyUi17 = api;
})(typeof window !== 'undefined' ? window : globalThis);
