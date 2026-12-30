/* room-name-title
   UI component (ui-65). Pure
   formatter: room name in,
   name title out. No DOM,
   fetch, globals, colours
   or emoji. Why: ui-23
   titled the room button
   and ui-64 its topic span,
   but the tc-room-row__name
   span itself carried no
   title, so hover on the
   truncated name line never
   spelled out the full room
   name. PAGE now puts this
   label only in the name
   span title: visible text,
   CSS and layout unchanged
   (owner #1566 design
   gate). An empty or
   malformed name yields no
   title: a faked name is
   worse than none. */
(function (root) {
  'use strict';

  /* name: rooms-line name. */
  function roomNameTitle(name) {
    if (typeof name !== 'string' || !name.trim())
      return '';
    return 'Room name: ' + name.trim();
  }

  var api = { roomNameTitle: roomNameTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomNameTitleUi65 = api;
})(typeof window !== 'undefined' ? window : globalThis);
