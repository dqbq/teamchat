/* task-panel-section-title
   UI component (ui-79). Pure
   formatter: heading/kind/
   count in, section title
   out. No DOM, fetch, globals,
   colours or emoji. Why:
   ui-76 titled the section
   head, ui-55 its heading
   and ui-44 its count span,
   but the tc-task-panel__
   section wrapper itself
   carried none, so hover
   on its body or border
   never spelled out the
   section together. PAGE
   now puts this label only
   in the section title:
   visible text, CSS and
   layout are
   unchanged (owner #1566
   design gate). Malformed
   heading yields no title:
   a faked section is
   worse than none. */
(function (root) {
  'use strict';

  /* title: section heading,
     required. kind/n: count
     when valid; absent or
     malformed count is
     omitted, never faked. */
  function taskPanelSectionTitle(title, kind, n) {
    if (typeof title !== 'string' || !title.trim()) return '';
    var base = 'Task panel section: ' + title.trim();
    if ((kind !== 'orders' && kind !== 'tasks') ||
        typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return base;
    return base + ' (' + n + (kind === 'orders'
      ? (n === 1 ? ' owner order' : ' owner orders')
      : (n === 1 ? ' engineer task' : ' engineer tasks')) + ')';
  }

  var api = { taskPanelSectionTitle: taskPanelSectionTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskPanelSectionTitleUi79 = api;
})(typeof window !== 'undefined' ? window : globalThis);
