/* title-badge UI component (ui-01).
   Pure formatter: room + unseen count in, document
   title out. No DOM, fetch, globals, colours or emoji.
   Why: the new-messages pill (ui-02) counts arrivals
   below the fold, but only inside the page -- an owner
   on another tab (agi-lab vs upgrade-lab tabs look
   identical) sees nothing. The tab title now carries
   the room and, only while unseen messages wait, the
   same count the pill shows, capped the same way.
   Zero unseen means no badge: a permanent (0) would
   train the eye to ignore the one signal that matters. */
(function (root) {
  'use strict';

  /* Room names are server-validated identifiers, but a
     title is plain text: strip control characters and
     surrounding space, cap the length so a long name
     cannot push the badge out of a narrow tab. */
  function cleanRoom(room) {
    return String(room == null ? '' : room)
      .replace(/[\x00-\x1f\x7f]/g, ' ')
      .replace(/\s+/g, ' ')
      .trim()
      .slice(0, 40)
      .trim();
  }

  function formatCount(unseen) {
    var n = Math.floor(Number(unseen));
    if (!isFinite(n) || n <= 0) return '';
    return n > 99 ? '99+' : String(n);
  }

  /* opts: {room, unseen}. Returns '(3) upgrade-lab -
     teamchat', 'upgrade-lab - teamchat' when nothing
     is unseen, '(3) teamchat' / 'teamchat' with no
     room. Invalid or negative unseen is no badge,
     never a negative or NaN count in the tab. */
  function formatTitle(opts) {
    opts = opts || {};
    var room = cleanRoom(opts.room);
    var count = formatCount(opts.unseen);
    var base = room ? room + ' - teamchat' : 'teamchat';
    return count ? '(' + count + ') ' + base : base;
  }

  var api = {
    cleanRoom: cleanRoom,
    formatCount: formatCount,
    formatTitle: formatTitle
  };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTitleBadge = api;
})(typeof window !== 'undefined' ? window : globalThis);
