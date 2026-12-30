/* message-agent-title UI component
   (ui-26). Pure formatter: agent/id
   in, message head title out. No DOM,
   fetch, globals, colours or emoji.
   Why: ui-25 gave the task row the
   full agent/status/task on hover,
   but the message head agent span is
   ellipsis-clipped (flex, min-width:0,
   nowrap, ellipsis) and a hover
   showed nothing -- a long agent
   name on a message was unreadable.
   PAGE now puts this label only in
   the agent span title ("Message
   #<id> from <agent>"): the visible
   agent/id/time/body, CSS and layout
   are unchanged (owner #1566 gate).
   Missing or malformed input yields
   no title: a faked sender context
   would be worse than none. */
(function (root) {
  'use strict';

  /* agent: string from the message
     line. id: positive integer when
     the message carries one; absent,
     null or 0 is legitimate and is
     omitted. A malformed id, or a
     missing agent, yields ''. */
  function messageAgentTitle(agent, id) {
    if (typeof agent !== 'string' || !agent) return '';
    if (id === undefined || id === null || id === 0) {
      return 'Message from ' + agent;
    }
    if (typeof id !== 'number' || !isFinite(id) ||
        id < 0 || Math.floor(id) !== id) return '';
    return 'Message #' + id + ' from ' + agent;
  }

  var api = { messageAgentTitle: messageAgentTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcMessageAgentTitleUi26 = api;
})(typeof window !== 'undefined' ? window : globalThis);
