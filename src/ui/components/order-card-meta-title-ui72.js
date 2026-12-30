/* order-card-meta-title
   UI component (ui-72). Pure
   formatter: agent/room in,
   meta title out. No DOM,
   fetch, globals, colours
   or emoji. Why: ui-43
   titled the footer agent
   span and ui-42 its room
   span, but the tc-order-
   card__meta footer wrapper
   itself carried none, so
   hover between those pieces
   never spelled out the
   order origin together.
   PAGE now puts this label
   only in the footer title:
   visible text, CSS and
   layout are unchanged
   (owner #1566 design
   gate). Malformed input
   yields no title: a faked
   order origin is worse
   than none. */
(function (root) {
  'use strict';

  /* agent: order agent name,
     required. room: room
     name when present;
     absent is omitted,
     malformed room is
     omitted, never faked. */
  function orderCardMetaTitle(agent, room) {
    if (typeof agent !== 'string' || !agent.trim()) return '';
    if (typeof room !== 'string' || !room.trim())
      return 'Order origin: ' + agent.trim();
    return 'Order origin: ' + agent.trim() +
      ' in ' + room.trim();
  }

  var api = { orderCardMetaTitle: orderCardMetaTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderCardMetaTitleUi72 = api;
})(typeof window !== 'undefined' ? window : globalThis);
