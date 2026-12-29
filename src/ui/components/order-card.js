/* order-card UI component (ui-01, brainGAS #225 assignment).
   Pure renderer for the Owner orders section (design-08: owner orders
   above engineer tasks): order in, escaped HTML out. Status badge is
   composed by the caller via status-badge.js (design-02 3-state spec)
   and passed as badgeHtml (trusted component output, never raw user
   text), same pattern as chat-message.js. No fetch, polling, DOM,
   globals, inline styles, raw colours or emoji. Same input, same
   output. Empty order text renders '' (nothing to act on). */
(function (root) {
  'use strict';
  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function posInt(v) {
    var n = Number(v);
    return Number.isInteger(n) && n > 0 ? n : 0;
  }

  /* opts: {id, text, agent, room, badgeHtml}
     id: message/task id of the order, shown as #id with a jump hook.
     agent: engineer the order is assigned to, if known yet. */
  function renderOrderCard(opts) {
    opts = opts || {};
    var text = opts.text == null ? '' : String(opts.text);
    if (!text.trim()) return '';
    var id = posInt(opts.id);
    var agent = opts.agent ? String(opts.agent) : '';
    var room = opts.room ? String(opts.room) : '';
    var aria = 'Owner order' + (id ? ' #' + id : '') +
      (agent ? ', assigned to ' + agent : ', unassigned') + ': ' + text;
    var html = '<article class="tc-order-card"' +
      (id ? ' data-order-id="' + id + '"' : '') +
      ' aria-label="' + esc(aria) + '">';
    html += '<header class="tc-order-card__head">' +
      '<span class="tc-order-card__label">Owner order</span>' +
      (id ? '<span class="tc-order-card__id">#' + id + '</span>' : '') +
      (opts.badgeHtml ? String(opts.badgeHtml) : '') +
      '</header>';
    html += '<p class="tc-order-card__text">' + esc(text) + '</p>';
    if (agent || room) {
      html += '<footer class="tc-order-card__meta">' +
        (agent ? '<span class="tc-order-card__agent">' + esc(agent) + '</span>' : '') +
        (room ? '<span class="tc-order-card__room">' + esc(room) + '</span>' : '') +
        '</footer>';
    }
    if (id) {
      html += '<button type="button" class="tc-order-card__jump"' +
        ' data-jump-to="' + id + '" aria-label="Jump to order message ' + id +
        '">View</button>';
    }
    return html + '</article>';
  }

  var api = { renderOrderCard: renderOrderCard };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcOrderCard = api;
})(typeof window !== 'undefined' ? window : globalThis);
