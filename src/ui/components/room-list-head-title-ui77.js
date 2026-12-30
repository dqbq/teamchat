/* room-list-head-title
   UI component (ui-77). Pure
   formatter: heading/count
   in, head title out. No
   DOM, fetch, globals,
   colours or emoji. Why:
   ui-28 titled the room
   count span, but the
   tc-room-list__head wrapper
   itself carried none, so
   hover on the heading or
   between those pieces never
   spelled out the room list
   header together. PAGE now
   puts this label only in
   the head title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). Malformed
   heading yields no title:
   a faked list header is
   worse than none. */
(function (root) {
  'use strict';

  /* title: list heading,
     required. n: room count
     when valid; absent or
     malformed count is
     omitted, never faked. */
  function roomListHeadTitle(title, n) {
    if (typeof title !== 'string' || !title.trim()) return '';
    var base = 'Room list header: ' + title.trim();
    if (typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return base;
    return base + ' (' + n + (n === 1 ? ' room' : ' rooms') + ')';
  }

  var api = { roomListHeadTitle: roomListHeadTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomListHeadTitleUi77 = api;
})(typeof window !== 'undefined' ? window : globalThis);
