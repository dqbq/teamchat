/* task-title UI component (ui-25).
   Pure formatter: agent/status/task in,
   task row title out. No DOM, fetch,
   globals, colours or emoji.
   Why: ui-24 gave the agent row the
   full name/role on hover, but the
   engineer task row still clips the
   agent name with an ellipsis, its
   aria-label names the full task, and
   a hover showed nothing -- a long
   agent name was unreadable without a
   screen reader. PAGE now puts this
   label only in the task row title
   ("Task for <agent>, status
   <status>: <task>"): the existing
   aria-label, visible agent/status/
   task, CSS and layout are unchanged
   (owner #1566 design gate).
   Missing or malformed input yields no
   title: a faked task context would
   be worse than none. */
(function (root) {
  'use strict';

  /* agent/status/task: strings from the
     tasks line. Empty status is
     legitimate (a task may declare
     none) and is omitted; a non-string
     status, or a missing agent/task,
     yields ''. */
  function taskTitle(agent, status, task) {
    if (typeof agent !== 'string' || !agent) return '';
    if (typeof status !== 'string') return '';
    if (typeof task !== 'string' || !task) return '';
    return 'Task for ' + agent +
      (status ? ', status ' + status : '') + ': ' + task;
  }

  var api = { taskTitle: taskTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskTitleUi25 = api;
})(typeof window !== 'undefined' ? window : globalThis);
