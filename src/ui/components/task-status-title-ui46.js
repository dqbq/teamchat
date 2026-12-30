/* task-status-title UI
   component (ui-46). Pure
   formatter: task status in,
   status label title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-25 titled
   the whole task row, but the
   neighbouring status span
   carried only the bare status
   word, so hover never spelled
   out that the word is the
   task status. PAGE now puts
   this label only in the
   status span title: visible
   status, CSS and layout are
   unchanged (owner #1566
   design gate). A malformed
   status yields no title: a
   faked status label is worse
   than none. */
(function (root) {
  'use strict';

  /* s: task status word. */
  function taskStatusTitle(s) {
    if (typeof s !== 'string' || !s.trim()) return '';
    return 'Task status: ' + s.trim();
  }

  var api = { taskStatusTitle: taskStatusTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskStatusTitleUi46 = api;
})(typeof window !== 'undefined' ? window : globalThis);
