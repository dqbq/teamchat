/* message-time UI component (ui-18).
   Pure formatter: ISO time in, clock label out.
   No DOM, fetch, globals, colours or emoji.
   Why: PAGE already fetches /api/message-times
   for the day divider, but a message itself
   showed no time at all -- in a long room the
   owner could not tell whether an order landed
   a minute or a day ago without counting ids.
   The meta head now carries the message clock
   time in the viewer's local timezone (the same
   local-day basis the divider groups by), as a
   real <time datetime> element in PAGE. Missing
   or malformed time yields no label: a faked
   clock would be worse than none. 24-hour
   HH:MM, zero-padded, tabular in CSS, so times
   align when scanning; the day divider above
   already carries the date, so none repeats. */
(function (root) {
  'use strict';

  /* iso: string from /api/message-times.
     Returns 'HH:MM' local, or '' when absent
     or unparseable. */
  function clockLabel(iso) {
    if (typeof iso !== 'string' || !iso) return '';
    var d = new Date(iso);
    if (isNaN(d)) return '';
    var h = String(d.getHours()).padStart(2, '0');
    var m = String(d.getMinutes()).padStart(2, '0');
    return h + ':' + m;
  }

  var api = { clockLabel: clockLabel };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcMessageTimeUi18 = api;
})(typeof window !== 'undefined' ? window : globalThis);
