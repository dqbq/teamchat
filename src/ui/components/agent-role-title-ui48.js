/* agent-role-title UI
   component (ui-48). Pure
   formatter: agent role in,
   role label title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-24 titled
   the whole agent row and
   ui-31 the Name input, but
   the role span itself carried
   only the bare role, clipped
   with an ellipsis, so hover
   on the role never spelled
   out that it is the agent
   role. PAGE now puts this
   label only in the role span
   title: visible role, CSS
   and layout are unchanged
   (owner #1566 design gate).
   A malformed role yields no
   title: a faked role label
   is worse than none. */
(function (root) {
  'use strict';

  /* r: agent role text. */
  function agentRoleTitle(r) {
    if (typeof r !== 'string' || !r.trim()) return '';
    return 'Agent role: ' + r.trim();
  }

  var api = { agentRoleTitle: agentRoleTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAgentRoleTitleUi48 = api;
})(typeof window !== 'undefined' ? window : globalThis);
