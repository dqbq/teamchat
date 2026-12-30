/* task-agent-title UI
   component (ui-47). Pure
   formatter: task agent in,
   agent label title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-25 titled
   the whole task row and
   ui-46 the status span, but
   the neighbouring agent span
   carried only the bare agent
   name, so hover never spelled
   out that the name is the
   task agent. PAGE now puts
   this label only in the
   agent span title: visible
   agent, CSS and layout are
   unchanged (owner #1566
   design gate). A malformed
   agent yields no title: a
   faked agent label is worse
   than none. */
(function (root) {
  'use strict';

  /* a: task agent name. */
  function taskAgentTitle(a) {
    if (typeof a !== 'string' || !a.trim()) return '';
    return 'Task agent: ' + a.trim();
  }

  var api = { taskAgentTitle: taskAgentTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskAgentTitleUi47 = api;
})(typeof window !== 'undefined' ? window : globalThis);
