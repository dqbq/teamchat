/* agent-count-title UI component
   (ui-29). Pure formatter: agent
   count in, count title out. No DOM,
   fetch, globals, colours or emoji.
   Why: ui-28 titled the Rooms head
   count, but the Agents panel head
   is a bare "Agents" heading with
   no count at all and a hover
   showed nothing -- how many
   agents exist was only countable
   by eye, singular/plural aside.
   PAGE now puts this label only in
   the heading title ("1 agent" /
   "N agents", initial 0 splice
   plus loadAgents() update): the
   visible heading, CSS and layout
   are unchanged (owner #1566
   design gate). Missing or
   malformed input yields no title:
   a faked count would be worse. */
(function (root) {
  'use strict';

  /* count: integer agent-line count.
     A missing, negative or fractional
     count yields ''. */
  function agentCountTitle(count) {
    if (!Number.isInteger(count) || count < 0) return '';
    return count + (count === 1 ? ' agent' : ' agents');
  }

  var api = { agentCountTitle: agentCountTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAgentCountTitleUi29 = api;
})(typeof window !== 'undefined' ? window : globalThis);
