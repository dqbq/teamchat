/* room-header-title UI component
   (ui-27). Pure formatter: room name
   in, header title out. No DOM, fetch,
   globals, colours or emoji.
   Why: ui-23 gave the room button the
   full name/topic on hover, but the
   room header heading itself is
   ellipsis-clipped (flex, min-width:0,
   nowrap, ellipsis) and a hover
   showed nothing -- a long current
   room name was unreadable in the
   header. PAGE now puts this label
   only in the heading title ("Current
   room: <name>", initial __ROOM__
   splice plus pick() update): the
   visible room name, CSS and layout
   are unchanged (owner #1566 gate).
   Missing or malformed input yields
   no title: a faked room context
   would be worse than none. */
(function (root) {
  'use strict';

  /* name: string from the room line.
     A missing or malformed name
     yields ''. */
  function roomHeaderTitle(name) {
    if (typeof name !== 'string' || !name) return '';
    return 'Current room: ' + name;
  }

  var api = { roomHeaderTitle: roomHeaderTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomHeaderTitleUi27 = api;
})(typeof window !== 'undefined' ? window : globalThis);
