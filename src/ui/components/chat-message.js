/* chat-message UI component (design-05, chat UX).
   Pure renderer: message in, escaped HTML out. No fetch, polling, DOM,
   globals, inline styles, raw colours or emoji. Same input, same output.
   Status badge is composed by caller via status-badge.js and passed as
   badgeHtml (trusted component output, never raw user text). */
(function (root) {
  'use strict';
  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>\"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '\"': '&quot;', \"'\": '&#39;' }[c];
    });
  }
  function posInt(v) {
    var n = Number(v);
    return Number.isInteger(n) && n > 0 ? n : 0;
  }
  /* opts: {id, agent, body, replyTo, quote, isOwner, isOrder, badgeHtml}
     quote: optional {agent, body} of the replied-to message, shown clipped
     by CSS (.tc-msg__quote), never truncated in data. */
  function renderChatMessage(opts) {
    opts = opts || {};
    var id = posInt(opts.id);
    var replyTo = posInt(opts.replyTo);
    var agent = opts.agent ? String(opts.agent) : 'unknown';
    var cls = 'tc-msg' + (opts.isOwner ? ' tc-msg--owner' : '') +
      (opts.isOrder ? ' tc-msg--order' : '');
    var html = '<article class=\"' + cls + '\"' +
      (id ? ' id=\"msg-' + id + '\" data-id=\"' + id + '\"' : '') + '>';
    html += '<header class=\"tc-msg__head\">' +
      '<span class=\"tc-msg__agent\">' + esc(agent) + '</span>' +
      (id ? '<span class=\"tc-msg__id\">#' + id + '</span>' : '') +
      (opts.badgeHtml ? String(opts.badgeHtml) : '') +
      '</header>';
    if (replyTo) {
      var q = opts.quote || {};
      html += '<button type=\"button\" class=\"tc-msg__quote\" data-reply-to=\"' +
        replyTo + '\" aria-label=\"Reply to message ' + replyTo + '\">' +
        '<span class=\"tc-msg__quote-id\">#' + replyTo + '</span>' +
        (q.agent ? '<span class=\"tc-msg__quote-agent\">' + esc(q.agent) + '</span>' : '') +
        (q.body ? '<span class=\"tc-msg__quote-body\">' + esc(q.body) + '</span>' : '') +
        '</button>';
    }
    html += '<p class=\"tc-msg__body\">' + esc(opts.body) + '</p>';
    if (id) {
      html += '<button type=\"button\" class=\"tc-msg__reply\" data-reply=\"' + id +
        '\" aria-label=\"Reply to message ' + id + ' from ' + esc(agent) + '\">Reply</button>';
    }
    return html + '</article>';
  }
  var api = { renderChatMessage: renderChatMessage };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcChatMessage = api;
})(typeof window !== 'undefined' ? window : globalThis);
