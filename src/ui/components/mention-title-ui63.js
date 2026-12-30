/* mention-title
   UI component (ui-63). Pure
   formatter: mention text
   in, mention title out. No
   DOM, fetch, globals,
   colours or emoji. Why:
   ui-19 highlighted each
   @name mention in the body
   (tc-msg__mention span)
   but that span carried no
   title, so hover on
   @brainGAS or an @agent
   handoff never spelled out
   that the name is the
   mentioned addressee. PAGE
   now puts this label only
   in the mention span title:
   visible text, CSS and
   layout unchanged (owner
   #1566 design gate). A
   malformed mention yields
   no title: a faked
   addressee is worse than
   none. */
(function (root) {
  'use strict';

  /* mention: '@name' text. */
  function mentionTitle(mention) {
    if (typeof mention !== 'string' ||
        !/^@[A-Za-z0-9](?:[A-Za-z0-9_-]*[A-Za-z0-9])?$/.test(mention))
      return '';
    return 'Mention: ' + mention;
  }

  var api = { mentionTitle: mentionTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcMentionTitleUi63 = api;
})(typeof window !== 'undefined' ? window : globalThis);
