/* agent-row UI component (design-07, design-02 badge tokens, design-10 registry).
   Pure renderer: agent in, escaped HTML out. No fetch, polling, DOM,
   globals, inline styles or raw colours. Same input, same output. */
(function (root) {
  'use strict';
  var LABELS = { working: 'Working', waiting: 'Waiting', asking: 'Asking brainGAS' };
  var RAW = {
    working: 'working', active: 'working', in_progress: 'working',
    waiting: 'waiting', idle: 'waiting', queued: 'waiting', assigned: 'waiting',
    asking: 'asking', asked: 'asking', done: 'asking', complete: 'asking'
  };
  function esc(s) {
    return String(s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function normalizeAgentStatus(raw) {
    if (raw == null) return 'waiting';
    return RAW[String(raw).trim().toLowerCase()] || 'waiting';
  }
  function teamOf(name) {
    var m = String(name || '').match(/^([a-z]+(?:-eng)?)-\d+$/);
    return m ? m[1] : 'team';
  }
  function renderAgentRow(agent) {
    agent = agent || {};
    var name = String(agent.name || '').trim();
    if (!name) return '';
    var role = String(agent.role || '').trim();
    var status = normalizeAgentStatus(agent.status);
    var label = LABELS[status];
    var last = String(agent.lastActive || '').trim();
    var aria = name + (role ? ', ' + role : '') + ', ' + label + (last ? ', last active ' + last : '');
    return '<div class="tc-agent-row tc-agent-row--' + status + '" data-team="' + esc(teamOf(name)) +
      '" aria-label="' + esc(aria) + '">' +
      '<span class="tc-agent-row__name">' + esc(name) + '</span>' +
      (role ? '<span class="tc-agent-row__role">' + esc(role) + '</span>' : '') +
      '<span class="tc-agent-row__status">' + esc(label) + '</span>' +
      (last ? '<span class="tc-agent-row__last">' + esc(last) + '</span>' : '') +
      '</div>';
  }
  var api = { normalizeAgentStatus: normalizeAgentStatus, teamOf: teamOf, renderAgentRow: renderAgentRow };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAgentRow = api;
})(typeof window !== 'undefined' ? window : globalThis);
