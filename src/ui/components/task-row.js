/* task-row component (design-08 tasks/orders UX).
   Pure renderer for the Engineer tasks section: agent + status +
   task text in, escaped HTML out. Owner orders use order-card +
   status-badge instead; engineer tasks carry no badge (noise rule,
   design-02). No fetch/polling/DOM, no raw colour, no inline style:
   classes consume src/design tokens. Unknown/empty task renders ''. */
'use strict';
function esc(s) {
  return String(s).replace(/[&<>\"']/g, function (c) {
    return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
  });
}
function renderTaskRow(opts) {
  opts = opts || {};
  var agent = opts.agent ? String(opts.agent) : '';
  var task = opts.task ? String(opts.task) : '';
  var status = opts.status ? String(opts.status) : '';
  if (!agent || !task) return '';
  var aria = 'Task for ' + agent + (status ? ', status ' + status : '') + ': ' + task;
  return '<div class="tc-task-row" aria-label="' + esc(aria) + '">'
    + '<span class="tc-task-row__agent">' + esc(agent) + '</span>'
    + (status ? '<span class="tc-task-row__status">' + esc(status) + '</span>' : '')
    + '<span class="tc-task-row__task">' + esc(task) + '</span></div>';
}
if (typeof module !== 'undefined' && module.exports) {
  module.exports = { renderTaskRow: renderTaskRow };
}
