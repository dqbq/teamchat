/* task-panel-head-title
   UI component (ui-76). Pure
   formatter: heading/kind/
   count in, head title out.
   No DOM, fetch, globals,
   colours or emoji. Why:
   ui-55 titled the section
   heading and ui-44 its
   count span, but the
   tc-task-panel__head
   wrapper itself carried
   none, so hover between
   those pieces never spelled
   out the section header
   together. PAGE now puts
   this label only in the
   head title: visible text,
   CSS and layout are
   unchanged (owner #1566
   design gate). Malformed
   heading yields no title:
   a faked section header is
   worse than none. */
(function (root) {
  'use strict';

  /* title: section heading,
     required. kind/n: count
     when valid; absent or
     malformed count is
     omitted, never faked. */
  function taskPanelHeadTitle(title, kind, n) {
    if (typeof title !== 'string' || !title.trim()) return '';
    var base = 'Task section header: ' + title.trim();
    if ((kind !== 'orders' && kind !== 'tasks') ||
        typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return base;
    return base + ' (' + n + (kind === 'orders'
      ? (n === 1 ? ' owner order' : ' owner orders')
      : (n === 1 ? ' engineer task' : ' engineer tasks')) + ')';
  }

  var api = { taskPanelHeadTitle: taskPanelHeadTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskPanelHeadTitleUi76 = api;
})(typeof window !== 'undefined' ? window : globalThis);
