/* task-line parser (ui-01, api-02 #568 [task#id] contract).
   Pure parser for one /api/tasks line:
     <agent> [<status>] [task#<id>] <task>
   The [task#id] field is the tasks row id (api-02 ad1ddfa), NOT a
   message id: it gives order-card/task-row a stable data-order-id /
   data-task-id anchor, but must not be treated as jump-to-message
   until tasks carry a message_id link (api-02 #568 option 2).
   Legacy lines without the field still parse with taskId 0. Only the
   field in its contract position is consumed, so a task body that
   itself starts with "[task#9]" stays intact. No fetch/DOM/globals
   beyond the TcTaskLine namespace, same pattern as order-card.js. */
(function (root) {
  'use strict';
  var LINE = /^([A-Za-z0-9_-]+) \[([a-z]+)\] (?:\[task#([1-9][0-9]*)\] )?(.+)$/;

  function parseTaskLine(line) {
    if (line == null) return null;
    var m = LINE.exec(String(line).replace(/[\r\n]+$/, ''));
    if (!m) return null;
    return {
      agent: m[1],
      status: m[2],
      taskId: m[3] ? Number(m[3]) : 0,
      task: m[4]
    };
  }

  /* Attribute string for a parsed line, '' when there is no valid id.
     taskId is digits-only by construction, so no escaping is needed;
     anything not produced by parseTaskLine is re-validated here. */
  function taskIdAttrs(parsed) {
    var id = parsed && Number(parsed.taskId);
    if (!Number.isInteger(id) || id <= 0) return '';
    return ' data-task-id="' + id + '" data-order-id="' + id + '"';
  }

  var api = { parseTaskLine: parseTaskLine, taskIdAttrs: taskIdAttrs };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskLine = api;
})(typeof window !== 'undefined' ? window : globalThis);
