/* agent-title UI component (ui-24).
   Pure formatter: agent name/role in,
   agent row title out. No DOM, fetch,
   globals, colours or emoji.
   Why: ui-23 gave the room button the
   full topic on hover, but the agent
   row still clips both name and role
   with an ellipsis (and hides the role
   outright on narrow screens), its
   aria-label names the full agent, and
   a hover showed nothing -- a long role
   was unreadable without a screen
   reader. PAGE now puts this label
   only in the agent row title
   ("Agent <name>, <role>"): the
   existing aria-label, visible
   name/role, CSS and layout are
   unchanged (owner #1566 design gate).
   Missing or malformed input yields no
   title: a faked agent context would
   be worse than none. */
(function (root) {
  'use strict';

  /* name/role: strings from the agents
     line. Empty role is legitimate (an
     agent may declare none) and is
     omitted; a non-string role, or a
     missing name, yields ''. */
  function agentTitle(name, role) {
    if (typeof name !== 'string' || !name) return '';
    if (typeof role !== 'string') return '';
    return 'Agent ' + name + (role ? ', ' + role : '');
  }

  var api = { agentTitle: agentTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAgentTitleUi24 = api;
})(typeof window !== 'undefined' ? window : globalThis);
