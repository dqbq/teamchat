/* task-section-heading-title
   UI component (ui-55). Pure
   formatter: section heading
   in, heading title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-44 titled
   the section count span and
   ui-54 the task text, but the
   tc-task-panel__title heading
   (Owner orders / Engineer
   tasks) carried no title, so
   hover never spelled out that
   the heading names a task
   section. PAGE now puts this
   label only in the heading
   title: visible heading, CSS
   and layout are unchanged
   (owner #1566 design gate).
   A malformed heading yields
   no title: a faked section
   label is worse than none. */
(function (root) {
  'use strict';

  /* x: section heading text. */
  function taskSectionHeadingTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Task section: ' + x.trim();
  }

  var api = { taskSectionHeadingTitle: taskSectionHeadingTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskSectionHeadingTitleUi55 = api;
})(typeof window !== 'undefined' ? window : globalThis);
