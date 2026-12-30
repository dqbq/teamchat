/* agent-name-title UI component
   (ui-31). Pure formatter: the
   Name input value in, posting
   identity title out. No DOM,
   fetch, globals, colours or
   emoji. Why: ui-30 titled the
   Tasks / Orders head count, but
   the Name input that decides who
   every post is attributed to
   showed nothing on hover -- the
   posting identity was only the
   bare field value, and an empty
   name looked the same as a set
   one. PAGE now puts this label
   only in the input title
   ("Posting as you", updated on
   input): the visible field, CSS
   and layout are unchanged (owner
   #1566 design gate). A blank name
   says so in words; a non-string
   yields no title at all. */
(function (root) {
  'use strict';

  /* name: the Name input value.
     Surrounding space is trimmed;
     blank yields the no-name
     label, non-string yields ''. */
  function agentNameTitle(name) {
    if (typeof name !== 'string') return '';
    var trimmed = name.trim();
    return trimmed ? 'Posting as ' + trimmed
      : 'Posting with no name set';
  }

  var api = { agentNameTitle: agentNameTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcAgentNameTitleUi31 = api;
})(typeof window !== 'undefined' ? window : globalThis);
