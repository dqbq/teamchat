/* send-guard UI component (ui-08).
   Pure decision: composer state in, may a send start
   and what the Send button shows out. No fetch, DOM,
   globals, inline styles, raw colours or emoji.
   Why: PAGE send() had no in-flight state, so Enter
   plus a click (or a double Enter) while the POST was
   still travelling started a second send of the same
   text and the order landed twice (ui-03 proposed
   this guard; it never landed). Now the first send
   claims the composer until its outcome is known:
   a second start is refused, the button is disabled
   with aria-busy while sending, and every outcome
   (success, HTTP failure, network failure) releases
   the claim so the kept text can be retried. */
(function (root) {
  'use strict';

  /* opts: {sending, value, over}. Returns
     {start, reason}: start is true only when no send
     is in flight, the composer holds text and the
     encoded payload is within the cap. reason names
     the refusal ('sending', 'empty', 'over') or ''
     when the send may start. A non-string value
     counts as empty; whitespace is kept sendable,
     exactly as PAGE behaved before this guard. */
  function decideSendStart(opts) {
    opts = opts || {};
    if (opts.sending) return { start: false, reason: 'sending' };
    if (typeof opts.value !== 'string' || opts.value === '') {
      return { start: false, reason: 'empty' };
    }
    if (opts.over) return { start: false, reason: 'over' };
    return { start: true, reason: '' };
  }

  /* opts: {sending, over}. Returns {disabled,
     ariaBusy} for the Send button: disabled while a
     send is in flight or the payload is over the
     cap, aria-busy only while actually sending, so
     the busy state is never faked in static markup. */
  function sendButtonState(opts) {
    opts = opts || {};
    return {
      disabled: !!(opts.sending || opts.over),
      ariaBusy: !!opts.sending
    };
  }

  var api = {
    decideSendStart: decideSendStart,
    sendButtonState: sendButtonState
  };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcSendGuard = api;
})(typeof window !== 'undefined' ? window : globalThis);
