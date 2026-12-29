/* task-panel planner (ui-02, ui-01 #600 task-line proposal).
   Pure planner for the tasks panel: /api/tasks plain-text lines in,
   render-ready model out. Parsing is NOT re-implemented here: it
   reuses task-line parseTaskLine/taskIdAttrs (injected, global
   TcTaskLine, or sibling require), so the [task#id] contract has a
   single truth. Owner orders (agent == ownerAgent, default
   'brainGAS', the same split the PAGE uses today) are partitioned
   above engineer tasks; each section is sorted by status priority
   (working first, received/assigned next, unknown after that, done
   last), then taskId ascending with legacy id-less lines last,
   then input order, so the sort is stable and total. Duplicate
   taskIds (overlapping refetch) keep the first occurrence; blank
   lines are ignored, malformed lines are counted, never rendered.
   taskId is the tasks row id, NOT a message id: entries carry
   data-task-id/data-order-id attrs only, never a jump hook.
   No fetch, polling, DOM, inline styles, raw colours or emoji.
   PAGE wiring is a later coordinated slice; this planner makes it
   mechanical. Same input, same output, inputs never mutated. */
(function (root) {
  'use strict';

  var STATUS_PRIORITY = {
    working: 0, active: 0,
    received: 1, assigned: 1, pending: 1, queued: 1, order: 1,
    done: 3, complete: 3, completed: 3
  };

  function statusPriority(status) {
    var p = STATUS_PRIORITY[String(status || '').toLowerCase()];
    return typeof p === 'number' ? p : 2;
  }

  function resolveTaskLine(injected) {
    if (injected && typeof injected.parseTaskLine === 'function') {
      return injected;
    }
    if (root && root.TcTaskLine &&
        typeof root.TcTaskLine.parseTaskLine === 'function') {
      return root.TcTaskLine;
    }
    if (typeof require === 'function' &&
        typeof module !== 'undefined' && module.exports) {
      try {
        return require('./task-line.js');
      } catch (e) {
        return null;
      }
    }
    return null;
  }

  function toLines(input) {
    if (typeof input === 'string') return input.split(/\r?\n/);
    if (Array.isArray(input)) return input.slice();
    return [];
  }

  function compareEntries(a, b) {
    var pa = statusPriority(a.status);
    var pb = statusPriority(b.status);
    if (pa !== pb) return pa - pb;
    /* Known ids ascending; legacy taskId 0 (unknown age) last. */
    if (a.taskId && b.taskId && a.taskId !== b.taskId) {
      return a.taskId - b.taskId;
    }
    if (!!a.taskId !== !!b.taskId) return a.taskId ? -1 : 1;
    return a.index - b.index;
  }

  /* input: /api/tasks body string or array of lines.
     opts: {ownerAgent, taskLine} — taskLine injects the parser
     module (PAGE bundled copy); ownerAgent defaults to 'brainGAS'.
     Returns {orders, tasks, orderCount, taskCount, totalCount,
     duplicateCount, invalidCount, hasOrders, hasTasks, isEmpty}.
     Each entry: {kind, agent, status, taskId, task, attrs}. */
  function planTaskPanel(input, opts) {
    opts = opts || {};
    var ownerAgent = opts.ownerAgent ? String(opts.ownerAgent) : 'brainGAS';
    var taskLine = resolveTaskLine(opts.taskLine);
    var orders = [];
    var tasks = [];
    var seen = {};
    var duplicateCount = 0;
    var invalidCount = 0;

    toLines(input).forEach(function (line, index) {
      if (line == null || String(line).trim() === '') return;
      var parsed = taskLine ? taskLine.parseTaskLine(line) : null;
      if (!parsed) {
        invalidCount += 1;
        return;
      }
      if (parsed.taskId > 0) {
        if (seen[parsed.taskId]) {
          duplicateCount += 1;
          return;
        }
        seen[parsed.taskId] = true;
      }
      var kind = parsed.agent === ownerAgent ? 'order' : 'task';
      var entry = {
        kind: kind,
        agent: parsed.agent,
        status: parsed.status,
        taskId: parsed.taskId,
        task: parsed.task,
        attrs: typeof taskLine.taskIdAttrs === 'function'
          ? taskLine.taskIdAttrs(parsed) : '',
        index: index
      };
      if (kind === 'order') orders.push(entry);
      else tasks.push(entry);
    });

    orders.sort(compareEntries);
    tasks.sort(compareEntries);
    orders.forEach(function (e) { delete e.index; });
    tasks.forEach(function (e) { delete e.index; });

    return {
      orders: orders,
      tasks: tasks,
      orderCount: orders.length,
      taskCount: tasks.length,
      totalCount: orders.length + tasks.length,
      duplicateCount: duplicateCount,
      invalidCount: invalidCount,
      hasOrders: orders.length > 0,
      hasTasks: tasks.length > 0,
      isEmpty: orders.length === 0 && tasks.length === 0
    };
  }

  var api = { planTaskPanel: planTaskPanel, statusPriority: statusPriority };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcTaskPanel = api;
})(typeof window !== 'undefined' ? window : globalThis);
