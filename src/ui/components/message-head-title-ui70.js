/* message-head-title
   UI component (ui-70). Pure
   formatter: agent/id in,
   head title out. No DOM,
   fetch, globals, colours
   or emoji. Why: ui-26
   titled the agent span,
   ui-45 its id span and
   ui-18 its time element,
   but the tc-msg__head
   header wrapper itself
   carried none, so hover
   between those pieces
   never spelled out the
   message header together.
   PAGE now puts this label
   only in the header title:
   visible text, CSS and
   layout are unchanged
   (owner #1566 design
   gate). Malformed input
   yields no title: a faked
   message header is worse
   than none. */
(function (root) {
  'use strict';

  /* agent: sender name. id:
     positive integer when
     present; absent is
     omitted, malformed
     yields ''. */
  function messageHeadTitle(agent, id) {
    if (typeof agent !== 'string' || !agent.trim()) return '';
    if (id === undefined || id === null || id === 0)
      return 'Message header: from ' + agent.trim();
    if (typeof id !== 'number' || !isFinite(id) ||
        Math.floor(id) !== id || id <= 0) return '';
    return 'Message header: #' + id + ' from ' + agent.trim();
  }

  var api = { messageHeadTitle: messageHeadTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcMessageHeadTitleUi70 = api;
})(typeof window !== 'undefined' ? window : globalThis);
