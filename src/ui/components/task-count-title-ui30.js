/* task-count-title UI component
   (ui-30). Pure formatter: order
   and task counts in, breakdown
   title out. No DOM, fetch,
   globals, colours or emoji.
   Why: ui-29 titled the Agents
   head count, but the Tasks /
   Orders head is a bare heading
   with no count at all and a
   hover showed nothing -- the
   order/task split was only
   countable by eye inside the
   panel, singular/plural aside.
   PAGE now puts this label only
   in the heading title ("1 order,
   2 tasks", initial 0/0 splice
   plus loadTasks() update): the
   visible heading, CSS and layout
   are unchanged (owner #1566
   design gate). Missing or
   malformed input yields no
   title: a faked split would be
   worse than none. */
(function (root) {
  'use strict';

  /* orders/tasks: integer line
     counts. A missing, negative
     or fractional count yields
     ''. */
  function taskCountTitle(orders, tasks) {
    if (!Number.isInteger(orders) || orders < 0) return '';
    if (!Number.isInteger(tasks) || tasks < 0) return '';
    return orders + (orders === 1 ? ' order' : ' orders') +
      ', ' + tasks + (tasks === 1 ? ' task' : ' tasks');
  }

  var api = { taskCountTitle: taskCountTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskCountTitleUi30 = api;
})(typeof window !== 'undefined' ? window : globalThis);
