/* send-result UI component (ui-03).
   Pure decision + renderer: POST outcome in, keep/clear
   verdict and plain error words out. No fetch, DOM,
   globals, inline styles, raw colours or emoji.
   Why: PAGE send() used to clear the composer after any
   HTTP response, so a 403/413/500 silently ate the owner
   order, and a network failure threw with no words at
   all. Only a 2xx may clear the text; every failure
   keeps it and says so next to the composer. */
(function (root) {
  'use strict';

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;').replace(/'/g, '&#39;');
  }

  /* opts: {status: number} for an HTTP response, or
     {networkError: true} when fetch itself rejected.
     Returns {ok, keepText, message}; message is '' on
     success and plain words (never colour alone) on
     failure. A missing/invalid status is a failure:
     unknown outcome must never clear the text. */
  function decideSendResult(opts) {
    opts = opts || {};
    if (opts.networkError) {
      return {
        ok: false, keepText: true,
        message: 'Not sent - connection failed. ' +
          'Your text is kept; try again.'
      };
    }
    var status = Math.floor(Number(opts.status));
    if (isFinite(status) && status >= 200 && status < 300) {
      return { ok: true, keepText: false, message: '' };
    }
    if (isFinite(status) && status > 0) {
      return {
        ok: false, keepText: true,
        message: 'Not sent (' + status + '). ' +
          'Your text is kept; try again.'
      };
    }
    return {
      ok: false, keepText: true,
      message: 'Not sent. Your text is kept; try again.'
    };
  }

  /* Escaped error line for the composer, '' on success.
     role="alert": this fires only on the sender's own
     action, never on a poll re-render, so announcing it
     cannot spam. PAGE sets the same words via textContent. */
  function renderSendError(opts) {
    var r = decideSendResult(opts);
    if (r.ok) return '';
    return '<div class="tc-send-error" role="alert">' +
      esc(r.message) + '</div>';
  }

  var api = {
    decideSendResult: decideSendResult,
    renderSendError: renderSendError
  };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcSendResult = api;
})(typeof window !== 'undefined' ? window : globalThis);
