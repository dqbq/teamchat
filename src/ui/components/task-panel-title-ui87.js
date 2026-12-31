/* task-panel-title
   UI component (ui-87). Pure
   formatter: order/task
   counts in, panel title
   out. No DOM, fetch,
   globals, colours or
   emoji. Why: ui-30 titled
   the Tasks / Orders
   heading with the counts,
   ui-76/ui-79/ui-81 its
   section heads, sections
   and lists, but the
   id=tasks panel wrapper
   itself carried none, so
   hover in the gaps between
   sections never spelled
   out the panel together
   with both counts. PAGE
   now puts this label only
   in the wrapper title:
   visible text, CSS and
   layout are unchanged
   (owner #1566 design
   gate). Malformed count
   yields no title: a faked
   count is worse than
   none. */
(function (root) {
  'use strict';

  /* o/t: order and task
     counts, the same split
     loadTasks partitions. */
  function taskPanelTitle(o, t) {
    if (typeof o !== 'number' || !isFinite(o) ||
        Math.floor(o) !== o || o < 0 ||
        typeof t !== 'number' || !isFinite(t) ||
        Math.floor(t) !== t || t < 0) return '';
    return 'Task panel: ' + o + (o === 1 ? ' order' : ' orders') +
      ', ' + t + (t === 1 ? ' task' : ' tasks');
  }

  var api = { taskPanelTitle: taskPanelTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskPanelTitleUi87 = api;
})(typeof window !== 'undefined' ? window : globalThis);
