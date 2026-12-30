/* order-agent-title UI
   component (ui-43). Pure
   formatter: agent name in,
   agent title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-39 titled the
   order card, ui-41 its
   status badge and ui-42 its
   footer room span, but the
   footer agent span carried
   only the bare agent name, so
   hover never spelled out
   that the name is the agent
   the order is assigned to.
   PAGE now puts this label
   only in the agent span
   title: the visible name,
   card aria-label, CSS and
   layout are unchanged (owner
   #1566 design gate).
   Malformed text yields no
   title: a faked agent name
   is worse than none. */
(function (root) {
  'use strict';

  /* x: agent name (footer
     text), may be missing. */
  function orderAgentTitle(x) {
    if (typeof x !== 'string' || !x) return '';
    return 'Order agent: ' + x;
  }

  var api = { orderAgentTitle: orderAgentTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderAgentTitleUi43 = api;
})(typeof window !== 'undefined' ? window : globalThis);
