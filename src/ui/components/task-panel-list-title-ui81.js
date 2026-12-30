/* task-panel-list-title
   UI component (ui-81). Pure
   formatter: heading/kind/
   count in, list title out.
   No DOM, fetch, globals,
   colours or emoji. Why:
   ui-79 titled the section
   wrapper, ui-76 its head,
   ui-55 its heading and
   ui-44 its count span, but
   the tc-task-panel__list
   wrapper itself carried
   none, so hover in the
   gaps between its rows
   never spelled out the
   list together. PAGE now
   puts this label only in
   the list title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). Malformed
   heading yields no title:
   a faked list is worse
   than none. */
(function (root) {
  'use strict';

  /* title: section heading,
     required. kind/n: count
     when valid; absent or
     malformed count is
     omitted, never faked. */
  function taskPanelListTitle(title, kind, n) {
    if (typeof title !== 'string' || !title.trim()) return '';
    var base = 'Task panel list: ' + title.trim();
    if ((kind !== 'orders' && kind !== 'tasks') ||
        typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return base;
    return base + ' (' + n + (kind === 'orders'
      ? (n === 1 ? ' owner order' : ' owner orders')
      : (n === 1 ? ' engineer task' : ' engineer tasks')) + ')';
  }

  var api = { taskPanelListTitle: taskPanelListTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskPanelListTitleUi81 = api;
})(typeof window !== 'undefined' ? window : globalThis);
