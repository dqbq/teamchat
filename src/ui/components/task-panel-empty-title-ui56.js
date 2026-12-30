/* task-panel-empty-title
   UI component (ui-56). Pure
   formatter: empty-state text
   in, empty title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-55 titled
   the section heading, but the
   tc-task-panel__empty span
   ("no tasks") carried no
   title, so hover never spelled
   out that the panel is empty
   of owner orders and engineer
   tasks. PAGE now puts this
   label only in the empty span
   title: visible text, CSS and
   layout are unchanged (owner
   #1566 design gate). A
   malformed empty text yields
   no title: a faked empty
   label is worse than none. */
(function (root) {
  'use strict';

  /* x: empty-state text. */
  function taskPanelEmptyTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Task panel: ' + x.trim();
  }

  var api = { taskPanelEmptyTitle: taskPanelEmptyTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskPanelEmptyTitleUi56 = api;
})(typeof window !== 'undefined' ? window : globalThis);
