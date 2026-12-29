/* status-badge UI component (ui-01, design-02 spec, design-10 tokens).
   Pure renderer: status in, escaped HTML out. No fetch, polling, DOM,
   globals, inline styles or raw colours. Same input, same output.
   Markup matches src/design/badge.css contract. */
(function (root) {
  'use strict';
  var LABELS = { received: 'Order received', working: 'Working', done: 'Done' };
  var RAW = {
    pending: 'received', queued: 'received', assigned: 'received',
    order: 'received', received: 'received',
    in_progress: 'working', active: 'working', working: 'working',
    complete: 'done', completed: 'done', done: 'done'
  };
  var ICONS = {
    received: '<circle cx="6" cy="6" r="4.5" fill="none" stroke="currentColor" stroke-width="1.5"/>',
    working: '<circle cx="6" cy="6" r="4.5" fill="none" stroke="currentColor" stroke-width="1.5"/><path d="M6 1.5a4.5 4.5 0 0 1 0 9z" fill="currentColor"/>',
    done: '<path d="M2.5 6.5 5 9l4.5-5" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/>'
  };
  function esc(s) {
    return String(s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function normalizeOrderStatus(raw) {
    if (raw == null) return null;
    return RAW[String(raw).trim().toLowerCase()] || null;
  }
  function renderStatusBadge(opts) {
    opts = opts || {};
    var status = normalizeOrderStatus(opts.status);
    if (!status) return '';
    var label = LABELS[status];
    var assignee = opts.assignee ? String(opts.assignee) : '';
    var aria = 'Order status: ' + label + (assignee ? ', assigned to ' + assignee : '');
    return '<span class="tc-badge tc-badge--' + status + '" aria-label="' + esc(aria) + '">' +
      '<svg class="tc-badge__icon" viewBox="0 0 12 12" aria-hidden="true" focusable="false">' +
      ICONS[status] + '</svg>' +
      '<span class="tc-badge__label">' + esc(label) +
      (assignee ? ' - ' + esc(assignee) : '') + '</span></span>';
  }
  var api = { normalizeOrderStatus: normalizeOrderStatus, renderStatusBadge: renderStatusBadge };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcStatusBadge = api;
})(typeof window !== 'undefined' ? window : globalThis);
