/* room-row UI component (design-06 rooms sidebar UX, design-10 tokens).
   Pure renderer: room in, escaped HTML out. No fetch, polling, DOM,
   globals, inline styles or raw colours. Sidebar = navigation +
   attention: unread pill (99+ cap), active = aria-current + class. */
(function (root) {
  'use strict';
  function esc(s) {
    return String(s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function unreadLabel(n) {
    n = Math.floor(Number(n) || 0);
    if (n <= 0) return '';
    return n > 99 ? '99+' : String(n);
  }
  function renderRoomRow(opts) {
    opts = opts || {};
    var name = opts.name ? String(opts.name) : '';
    if (!name) return '';
    var topic = opts.topic ? String(opts.topic) : '';
    var active = !!opts.active;
    var unread = unreadLabel(opts.unread);
    var attention = !!opts.attention && !!unread;
    var aria = 'Room ' + name + (active ? ', current' : '') +
      (unread ? ', ' + unread + ' unread' : '') +
      (attention ? ', owner attention' : '');
    return '<button type="button" class="tc-room-row' +
      (active ? ' tc-room-row--active' : '') +
      (attention ? ' tc-room-row--attention' : '') +
      '" data-room="' + esc(name) + '"' +
      (active ? ' aria-current="true"' : '') +
      ' aria-label="' + esc(aria) + '">' +
      '<span class="tc-room-row__main">' +
      '<span class="tc-room-row__name"># ' + esc(name) + '</span>' +
      (topic ? '<span class="tc-room-row__topic">' + esc(topic) + '</span>' : '') +
      '</span>' +
      (unread ? '<span class="tc-room-row__unread" aria-hidden="true">' + unread + '</span>' : '') +
      '</button>';
  }
  var api = { renderRoomRow: renderRoomRow, unreadLabel: unreadLabel };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomRow = api;
})(typeof window !== 'undefined' ? window : globalThis);
