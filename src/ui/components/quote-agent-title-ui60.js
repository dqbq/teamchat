/* quote-agent-title
   UI component (ui-60). Pure
   formatter: quoted agent
   name in, agent title out.
   No DOM, fetch, globals,
   colours or emoji. Why:
   ui-21 titled the quote as
   a whole, but the tc-msg
   __quote-agent span inside
   it carried no title, so
   hover on the quoted name
   never spelled out that it
   is the quoted agent, not
   the message author. PAGE
   now puts this name only in
   the quote agent span
   title: visible text, CSS
   and layout unchanged
   (owner #1566 design
   gate). A malformed name
   yields no title: a faked
   quoted agent is worse
   than none. */
(function (root) {
  'use strict';

  /* x: quoted agent name. */
  function quoteAgentTitle(x) {
    if (typeof x !== 'string' || !x.trim()) return '';
    return 'Quoted agent: ' + x.trim();
  }

  var api = { quoteAgentTitle: quoteAgentTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcQuoteAgentTitleUi60 = api;
})(typeof window !== 'undefined' ? window : globalThis);
