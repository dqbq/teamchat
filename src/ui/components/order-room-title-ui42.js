/* order-room-title UI
   component (ui-42). Pure
   formatter: room name in,
   room title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-39 titled the
   order card and ui-41 its
   status badge, but the card
   footer room span carried
   only the bare room name, so
   hover never spelled out
   that the name is the room
   the order belongs to. PAGE
   now puts this label only in
   the room span title: the
   visible name, card
   aria-label, CSS and layout
   are unchanged (owner #1566
   design gate). Malformed
   text yields no title: a
   faked room name is worse
   than none. */
(function (root) {
  'use strict';

  /* x: room name (footer
     text), may be missing. */
  function orderRoomTitle(x) {
    if (typeof x !== 'string' || !x) return '';
    return 'Order room: ' + x;
  }

  var api = { orderRoomTitle: orderRoomTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderRoomTitleUi42 = api;
})(typeof window !== 'undefined' ? window : globalThis);
