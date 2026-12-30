/* room-count-title UI component
   (ui-28). Pure formatter: room
   count in, count title out. No DOM,
   fetch, globals, colours or emoji.
   Why: ui-27 gave the room header
   heading its full name on hover,
   but the Rooms head count is a bare
   number whose aria-label is the
   static "Room count" and a hover
   showed nothing -- the badge alone
   did not say what it counts, nor
   singular from plural. PAGE now
   puts this label only in the count
   span title ("1 room" / "N rooms",
   initial 0 splice plus loadRooms()
   update): the visible number, CSS
   and layout are unchanged (owner
   #1566 design gate). Missing or
   malformed input yields no title:
   a faked count would be worse. */
(function (root) {
  'use strict';

  /* count: integer room-line count.
     A missing, negative or fractional
     count yields ''. */
  function roomCountTitle(count) {
    if (!Number.isInteger(count) || count < 0) return '';
    return count + (count === 1 ? ' room' : ' rooms');
  }

  var api = { roomCountTitle: roomCountTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomCountTitleUi28 = api;
})(typeof window !== 'undefined' ? window : globalThis);
