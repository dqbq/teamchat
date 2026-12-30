/* task-text-title UI
   component (ui-54). Pure
   formatter: task text in,
   task text title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-46 titled
   the task status and ui-47
   its agent, and the row itself
   is titled, but the task text
   span carried no title, so
   hover never spelled out that
   the text is the task itself.
   PAGE now puts this label
   only in the task span title:
   visible text, CSS and layout
   are unchanged (owner #1566
   design gate). A malformed
   text yields no title: a faked
   task label is worse than
   none. */
(function (root) {
  'use strict';

  /* x: engineer task text. */
  function taskTextTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Task text: ' + x.trim();
  }

  var api = { taskTextTitle: taskTextTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskTextTitleUi54 = api;
})(typeof window !== 'undefined' ? window : globalThis);
