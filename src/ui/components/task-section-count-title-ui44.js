/* task-section-count-title UI
   component (ui-44). Pure
   formatter: section kind +
   count in, count title out.
   No DOM, fetch, globals,
   colours or emoji. Why:
   ui-30 titled the tasks head
   with both totals, but each
   task-panel section count
   span carried only the bare
   number (aria-hidden), so
   hover never spelled out
   whether it counts owner
   orders or engineer tasks.
   PAGE now puts this label
   only in the count span
   title: the visible number,
   aria-hidden, CSS and layout
   are unchanged (owner #1566
   design gate). Malformed
   kind or count yields no
   title: a faked count label
   is worse than none. */
(function (root) {
  'use strict';

  /* kind: 'orders' or 'tasks';
     n: section item count. */
  function taskSectionCountTitle(kind, n) {
    if (kind !== 'orders' && kind !== 'tasks') return '';
    if (typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return '';
    if (kind === 'orders') {
      return n + (n === 1 ? ' owner order' : ' owner orders');
    }
    return n + (n === 1 ? ' engineer task' : ' engineer tasks');
  }

  var api = { taskSectionCountTitle: taskSectionCountTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskSectionCountTitleUi44 = api;
})(typeof window !== 'undefined' ? window : globalThis);
