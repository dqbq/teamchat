/* room-list-items-title
   UI component (ui-82). Pure
   formatter: heading/count
   in, items title out. No
   DOM, fetch, globals,
   colours or emoji. Why:
   ui-77 titled the room list
   head and ui-28 its count
   span, but the
   tc-room-list__items wrapper
   itself carried none, so
   hover in the gaps between
   room rows never spelled
   out the items together.
   PAGE now puts this label
   only in the items title:
   visible text, CSS and
   layout are unchanged
   (owner #1566 design gate).
   Malformed heading yields
   no title: a faked list is
   worse than none. */
(function (root) {
  'use strict';

  /* title: list heading,
     required. n: room count
     when valid; absent or
     malformed count is
     omitted, never faked. */
  function roomListItemsTitle(title, n) {
    if (typeof title !== 'string' || !title.trim()) return '';
    var base = 'Room list items: ' + title.trim();
    if (typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return base;
    return base + ' (' + n + (n === 1 ? ' room' : ' rooms') + ')';
  }

  var api = { roomListItemsTitle: roomListItemsTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomListItemsTitleUi82 = api;
})(typeof window !== 'undefined' ? window : globalThis);
