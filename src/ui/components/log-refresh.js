/* log-refresh UI component (ui-05).
   Pure decision: previous/next rendered log HTML and
   placeholder state in, render/keep verdict out.
   No DOM, fetch, globals, colours or emoji.
   Why: PAGE load() polls every 3 seconds and used to
   reassign log.innerHTML wholesale even when the
   messages were unchanged. That wiped a text selection
   being copied out of the log (a verdict, a commit
   hash) and dropped keyboard focus from a reply
   button, although nothing new had arrived. Keeping
   the live DOM when the rendered HTML is identical
   preserves selection and focus; any real change
   (new message, room switch, own-name class, day
   divider) changes the HTML and renders as before.
   A skeleton/error placeholder always renders over,
   so recovery can never stick on the placeholder
   just because the HTML matches an older render. */
(function (root) {
  'use strict';

  /* opts: {previousHtml, nextHtml, showingPlaceholder}.
     Returns 'render' or 'keep'. A non-string nextHtml
     keeps the current log: a bad render must never
     blank messages the reader already has. A
     non-string previousHtml (nothing rendered yet)
     always renders. */
  function decideLogRefresh(opts) {
    opts = opts || {};
    if (typeof opts.nextHtml !== 'string') return 'keep';
    if (opts.showingPlaceholder) return 'render';
    if (typeof opts.previousHtml !== 'string') return 'render';
    return opts.previousHtml === opts.nextHtml ? 'keep' : 'render';
  }

  var api = { decideLogRefresh: decideLogRefresh };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcLogRefresh = api;
})(typeof window !== 'undefined' ? window : globalThis);
