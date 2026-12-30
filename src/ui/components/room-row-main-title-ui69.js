/* room-row-main-title
   UI component (ui-69). Pure
   formatter: room name and
   topic in, main title out.
   No DOM, fetch, globals,
   colours or emoji. Why:
   ui-23 titled the room
   button, ui-64 its topic
   span and ui-65 its name
   span, but the tc-room-
   row__main wrapper itself
   carried none, so hover
   between the two lines
   never spelled out the
   room details together.
   PAGE now puts this label
   only in the main span
   title: visible text, CSS
   and layout unchanged
   (owner #1566 design
   gate). A malformed name
   yields no title: a faked
   room is worse than none. */
(function (root) {
  'use strict';

  /* name/topic: rooms-line parts. */
  function roomRowMainTitle(name, topic) {
    if (typeof name !== 'string' || !name.trim())
      return '';
    var t = typeof topic === 'string' ? topic.trim() : '';
    return 'Room details: ' + name.trim() +
      (t ? ' - ' + t : '');
  }

  var api = { roomRowMainTitle: roomRowMainTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomRowMainTitleUi69 = api;
})(typeof window !== 'undefined' ? window : globalThis);
