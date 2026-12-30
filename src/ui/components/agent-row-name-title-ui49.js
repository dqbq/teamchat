/* agent-row-name-title UI
   component (ui-49). Pure
   formatter: agent name in,
   name label title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-24 titled
   the whole agent row, ui-31
   the Name input and ui-48
   the role span, but the name
   span itself carried only
   the bare name, clipped with
   an ellipsis, so hover on
   the name never spelled out
   that it is the agent name.
   PAGE now puts this label
   only in the name span
   title: visible name, CSS
   and layout are unchanged
   (owner #1566 design gate).
   A malformed name yields no
   title: a faked name label
   is worse than none. */
(function (root) {
  'use strict';

  /* n: agent name text. */
  function agentRowNameTitle(n) {
    if (typeof n !== 'string' || !n.trim()) return '';
    return 'Agent name: ' + n.trim();
  }

  var api = { agentRowNameTitle: agentRowNameTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAgentRowNameTitleUi49 = api;
})(typeof window !== 'undefined' ? window : globalThis);
