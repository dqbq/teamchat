/* room-title UI component (ui-23).
   Pure formatter: room name/topic/current
   in, room button title out. No DOM,
   fetch, globals, colours or emoji.
   Why: ui-22 gave the reply button the
   full target text on hover, but the room
   row still truncates name and topic with
   an ellipsis, its aria-label names only
   the room, and a hover showed nothing --
   a long topic was unreadable without
   switching rooms. PAGE now puts this
   label only in the room button title
   ("Room <name>: <full topic>"): the
   existing aria-label, aria-current,
   visible name/topic, CSS and layout are
   unchanged (owner #1566 design gate).
   Missing or malformed input yields no
   title: a faked room context would be
   worse than none. */
(function (root) {
  'use strict';

  /* name/topic: strings from the rooms
     line; current: true only for the room
     on screen. Empty topic is legitimate
     (a room may declare none) and is
     omitted; a non-string topic, or a
     missing name, yields ''. */
  function roomTitle(name, topic, current) {
    if (typeof name !== 'string' || !name) return '';
    if (typeof topic !== 'string') return '';
    return 'Room ' + name +
      (topic ? ': ' + topic : '') +
      (current === true ? ', current' : '');
  }

  var api = { roomTitle: roomTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomTitleUi23 = api;
})(typeof window !== 'undefined' ? window : globalThis);
