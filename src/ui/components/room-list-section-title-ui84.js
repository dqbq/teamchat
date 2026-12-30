/* room-list-section-title
   UI component (ui-84). Pure
   formatter: heading/count
   in, section title out. No
   DOM, fetch, globals,
   colours or emoji. Why:
   ui-77 titled the room list
   head, ui-83 its Rooms h3,
   ui-28 its count span and
   ui-82 its items wrapper,
   but the tc-room-list
   section itself carried
   none, so hover on the
   card never spelled it out
   with the count. PAGE now
   puts this label only in
   the section title: visible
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
  function roomListSectionTitle(title, n) {
    if (typeof title !== 'string' || !title.trim()) return '';
    var base = 'Room list section: ' + title.trim();
    if (typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return base;
    return base + ' (' + n + (n === 1 ? ' room' : ' rooms') + ')';
  }

  var api = { roomListSectionTitle: roomListSectionTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomListSectionTitleUi84 = api;
})(typeof window !== 'undefined' ? window : globalThis);
