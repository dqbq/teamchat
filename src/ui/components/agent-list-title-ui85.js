/* agent-list-title
   UI component (ui-85). Pure
   formatter: heading/count
   in, list title out. No
   DOM, fetch, globals,
   colours or emoji. Why:
   ui-29 titled the Agents
   heading with its count and
   ui-24 each agent row, but
   the id=agents list wrapper
   itself carried none, so
   hover in the gaps between
   agent rows never spelled
   out the list together with
   the count. PAGE now puts
   this label only in the
   wrapper title: visible
   text, CSS and layout are
   unchanged (owner #1566
   design gate). Malformed
   heading yields no title:
   a faked list is worse
   than none. */
(function (root) {
  'use strict';

  /* title: list heading,
     required. n: agent count
     when valid; absent or
     malformed count is
     omitted, never faked. */
  function agentListTitle(title, n) {
    if (typeof title !== 'string' || !title.trim()) return '';
    var base = 'Agent list: ' + title.trim();
    if (typeof n !== 'number' || !isFinite(n) ||
        Math.floor(n) !== n || n < 0) return base;
    return base + ' (' + n + (n === 1 ? ' agent' : ' agents') + ')';
  }

  var api = { agentListTitle: agentListTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAgentListTitleUi85 = api;
})(typeof window !== 'undefined' ? window : globalThis);
