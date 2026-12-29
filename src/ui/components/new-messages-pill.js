/* new-messages-pill UI component (ui-02).
   Pure logic + renderer: scroll metrics and count in, decision and
   escaped HTML out. No fetch, polling, DOM, globals, inline styles,
   raw colours or emoji. Same input, same output.
   Why: preserving scroll position while new messages arrive hides
   activity below the fold; always auto-scrolling destroys reading.
   Near the bottom (or own message) -> autoscroll. Scrolled up ->
   show a pill the reader can tap to jump to the latest message. */
(function (root) {
  'use strict';
  var DEFAULT_THRESHOLD_PX = 120;

  function num(v, fallback) {
    var n = Number(v);
    return isFinite(n) ? n : fallback;
  }

  function isNearBottom(metrics) {
    metrics = metrics || {};
    var scrollTop = num(metrics.scrollTop, 0);
    var clientHeight = num(metrics.clientHeight, 0);
    var scrollHeight = num(metrics.scrollHeight, 0);
    var threshold = num(metrics.threshold, DEFAULT_THRESHOLD_PX);
    if (threshold < 0) threshold = DEFAULT_THRESHOLD_PX;
    /* Content shorter than the viewport is always at the bottom. */
    return scrollHeight - (scrollTop + clientHeight) <= threshold;
  }

  /* Returns 'autoscroll', 'pill' or 'none'. */
  function decideScroll(opts) {
    opts = opts || {};
    var newCount = Math.floor(num(opts.newCount, 0));
    if (newCount <= 0) return 'none';
    if (opts.ownMessage) return 'autoscroll';
    return isNearBottom(opts) ? 'autoscroll' : 'pill';
  }

  function formatCount(count) {
    var n = Math.floor(num(count, 0));
    if (n <= 0) return '';
    return n > 99 ? '99+' : String(n);
  }

  function renderNewMessagesPill(opts) {
    opts = opts || {};
    var n = Math.floor(num(opts.count, 0));
    if (n <= 0) return '';
    var label = formatCount(n) + (n === 1 ? ' new message' : ' new messages');
    return '<button type="button" class="tc-new-messages-pill"' +
      ' data-action="scroll-to-latest" aria-live="polite"' +
      ' aria-label="' + label + ', jump to latest">' +
      '<span class="tc-new-messages-pill__count">' + formatCount(n) + '</span>' +
      '<span class="tc-new-messages-pill__label">' +
      (n === 1 ? 'new message' : 'new messages') + '</span></button>';
  }

  var api = {
    isNearBottom: isNearBottom,
    decideScroll: decideScroll,
    formatCount: formatCount,
    renderNewMessagesPill: renderNewMessagesPill
  };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcNewMessagesPill = api;
})(typeof window !== 'undefined' ? window : globalThis);
