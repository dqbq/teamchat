/* composer UI component (design-11).
   Pure renderer matching src/design/composer.css contract:
   .tc-composer > .tc-composer-input + .tc-composer-send,
   .tc-composer-meta > .tc-composer-count (.is-over when over limit).
   No fetch, DOM, inline style, raw colour or emoji. */
(function (root) {
  'use strict';
  var DEFAULT_LIMIT = 4000;
  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;').replace(/'/g, '&#39;');
  }
  function state(opts) {
    opts = opts || {};
    var value = String(opts.value == null ? '' : opts.value);
    var limit = Math.floor(Number(opts.limit));
    if (!isFinite(limit) || limit <= 0) limit = DEFAULT_LIMIT;
    var count = value.length;
    return {
      value: value, limit: limit, count: count,
      over: count > limit,
      empty: value.trim().length === 0,
      sending: !!opts.sending
    };
  }
  function canSend(opts) {
    var s = state(opts);
    return !s.empty && !s.over && !s.sending;
  }
  function renderComposer(opts) {
    opts = opts || {};
    var s = state(opts);
    var reply = '';
    if (opts.replyTo) {
      reply = '<div class="tc-composer-reply">Replying to #' +
        esc(opts.replyTo) +
        '<button type="button" class="tc-composer-reply-clear" ' +
        'data-action="clear-reply" aria-label="Cancel reply">x</button></div>';
    }
    return '<form class="tc-composer"' +
      (s.sending ? ' aria-busy="true"' : '') + '>' + reply +
      '<textarea class="tc-composer-input" rows="1" maxlength="' + s.limit +
      '" placeholder="' + esc(opts.placeholder || 'Message') +
      '" aria-label="Message">' + esc(s.value) + '</textarea>' +
      '<div class="tc-composer-meta"><span class="tc-composer-count' +
      (s.over ? ' is-over' : '') + '" aria-live="polite">' +
      s.count + '/' + s.limit + '</span></div>' +
      '<button type="submit" class="tc-composer-send"' +
      (canSend(opts) ? '' : ' disabled') + '>' +
      (s.sending ? 'Sending' : 'Send') + '</button></form>';
  }
  var api = { renderComposer: renderComposer, canSend: canSend, state: state };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.tcComposer = api;
})(typeof window !== 'undefined' ? window : this);
