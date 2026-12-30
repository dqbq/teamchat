/* room-list-title
   UI component (ui-83). Pure
   formatter: heading/count
   in, title title out. No
   DOM, fetch, globals,
   colours or emoji. Why:
   ui-77 titled the room list
   head, ui-28 its count span
   and ui-82 its items
   wrapper, but the
   tc-room-list__title h3
   itself carried none, so
   hover on the Rooms heading
   never spelled it out with
   the count. PAGE now puts
   this label only in the
   heading title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). Malformed
   heading yields no title:
   a faked list is worse
   than none. */
(function (root) {
  'use strict';

  /* title: list heading,
     required. n: room count
     when valid; absent or
     malformed count is
     omitted, never faked. */
  function roomListTitle(title, n) {
    if (typeof title !== 'string' || !title.trim()) return '';
    var base = 'Room list title: ' + title.trim();
    if (typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return base;
    return base + ' (' + n + (n === 1 ? ' room' : ' rooms') + ')';
  }

  var api = { roomListTitle: roomListTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomListTitleUi83 = api;
})(typeof window !== 'undefined' ? window : globalThis);
