/* relative-time UI component (ui-20).
   Pure formatter: ISO time + now in, age label
   out. No DOM, fetch, globals, colours or emoji.
   Why: ui-18 gave each message its HH:MM clock
   and the day divider its date, but neither says
   how old a message is without mental maths
   against the current time -- a screen reader
   hears a bare clock, a hover shows nothing.
   PAGE now puts this label only in the <time>
   title and aria-label ("Sent HH:MM, N minutes
   ago"): visible text, CSS and layout are
   unchanged (owner #1566 design gate). Missing,
   malformed or future time yields no label: a
   faked age would be worse than none, and a
   future stamp is clock skew, not freshness. */
(function (root) {
  'use strict';

  /* iso: string from /api/message-times.
     nowMs: epoch milliseconds (injected so the
     label is deterministic under test).
     Returns 'just now', 'N minute(s) ago',
     'N hour(s) ago' or 'N day(s) ago', or ''
     when absent, malformed or in the future. */
  function relativeLabel(iso, nowMs) {
    if (typeof iso !== 'string' || !iso) return '';
    var t = new Date(iso).getTime();
    var now = Number(nowMs);
    if (isNaN(t) || !isFinite(now)) return '';
    var s = Math.floor((now - t) / 1000);
    if (s < 0) return '';
    if (s < 60) return 'just now';
    var m = Math.floor(s / 60);
    if (m < 60) return m + (m === 1 ? ' minute ago' : ' minutes ago');
    var h = Math.floor(m / 60);
    if (h < 24) return h + (h === 1 ? ' hour ago' : ' hours ago');
    var d = Math.floor(h / 24);
    return d + (d === 1 ? ' day ago' : ' days ago');
  }

  var api = { relativeLabel: relativeLabel };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRelativeTimeUi20 = api;
})(typeof window !== 'undefined' ? window : globalThis);
