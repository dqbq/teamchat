/* enter-send UI component (ui-09).
   Pure decision: keydown event shape in, may Enter
   start a send out. No fetch, DOM, globals, inline
   styles, raw colours or emoji.
   Why: PAGE Enter-to-send had no IME guard, while
   the global keyboard shortcuts already refused to
   act during composition. Pressing Enter to confirm
   an IME candidate (for example while typing Bangla)
   therefore sent the half-composed message instead
   of confirming the candidate. Now Enter sends only
   when no composition is in progress; the legacy
   keyCode 229 (IME processing in older engines)
   never sends either. The composer is a single-line
   input, so no Shift+Enter newline case exists. */
(function (root) {
  'use strict';

  /* evt: {key, isComposing, keyCode}. Returns
     {send, reason}: send is true only for a plain
     Enter outside IME composition. reason names the
     refusal ('composing', 'not-enter') or '' when
     Enter may send. Composition wins over the key
     check, so a composing Enter is never a send;
     unknown event shapes never send. */
  function decideEnterSend(evt) {
    evt = evt || {};
    if (evt.isComposing || evt.keyCode === 229) {
      return { send: false, reason: 'composing' };
    }
    if (evt.key !== 'Enter') {
      return { send: false, reason: 'not-enter' };
    }
    return { send: true, reason: '' };
  }

  var api = { decideEnterSend: decideEnterSend };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcEnterSend = api;
})(typeof window !== 'undefined' ? window : globalThis);
