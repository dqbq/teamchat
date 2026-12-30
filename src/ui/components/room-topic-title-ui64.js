/* room-topic-title
   UI component (ui-64). Pure
   formatter: room topic in,
   topic title out. No DOM,
   fetch, globals, colours
   or emoji. Why: ui-23
   titled the room button,
   but the tc-room-row__topic
   span itself carried no
   title, so hover on the
   truncated topic line never
   spelled out that the text
   is the room topic in full.
   PAGE now puts this label
   only in the topic span
   title: visible text, CSS
   and layout unchanged
   (owner #1566 design
   gate). An empty or
   malformed topic yields no
   title: a faked topic is
   worse than none. */
(function (root) {
  'use strict';

  /* topic: rooms-line topic. */
  function roomTopicTitle(topic) {
    if (typeof topic !== 'string' || !topic.trim())
      return '';
    return 'Room topic: ' + topic.trim();
  }

  var api = { roomTopicTitle: roomTopicTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomTopicTitleUi64 = api;
})(typeof window !== 'undefined' ? window : globalThis);
