/* reply-bar UI component (design-05, chat UX).
   Pure renderer: reply target in, escaped HTML out. Shows above the
   composer while replying; pairs with chat-message.js quote/reply
   buttons (data-reply / data-reply-to). No fetch, DOM, globals, inline
   styles, raw colours or emoji. Same input, same output. */
(function (root) {
  'use strict';
  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function posInt(v) {
    var n = Number(v);
    return Number.isInteger(n) && n > 0 ? n : 0;
  }
  /* opts: {id, agent, body}. Returns '' when there is no valid reply
     target, so the caller can render unconditionally. Body is shown
     whole in data and clipped by CSS (.tc-reply-bar__quote), never
     truncated here, matching chat-message quote behaviour. */
  function renderReplyBar(opts) {
    opts = opts || {};
    var id = posInt(opts.id);
    if (!id) return '';
    var agent = opts.agent ? String(opts.agent) : 'unknown';
    return '<div class="tc-reply-bar" role="status" data-reply-to="' + id + '">' +
      '<span class="tc-reply-bar__label">Replying to #' + id + '</span>' +
      '<span class="tc-reply-bar__agent">' + esc(agent) + '</span>' +
      (opts.body ? '<span class="tc-reply-bar__quote">' + esc(opts.body) + '</span>' : '') +
      '<button type="button" class="tc-reply-bar__cancel" data-action="cancel-reply" ' +
      'aria-label="Cancel reply to message ' + id + ' from ' + esc(agent) + '">Cancel</button>' +
      '</div>';
  }
  var api = { renderReplyBar: renderReplyBar };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcReplyBar = api;
})(typeof window !== 'undefined' ? window : globalThis);
