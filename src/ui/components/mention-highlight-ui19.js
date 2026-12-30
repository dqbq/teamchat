/* mention-highlight UI component (ui-19).
   Pure splitter: body text in, segments out.
   No DOM, fetch, globals, colours or emoji.
   Why: ui-18 gave each message its clock, but
   the body still hides who it addresses. An
   order mentioning @brainGAS got only a card
   edge; in a long body the mention itself was
   plain text, easy to miss when scanning, and
   @agent handoffs were invisible. PAGE now
   wraps each mention segment in a token-only
   span, escaping every segment first, so the
   highlight can never become markup injection.
   A mention is @name at a word boundary: start
   of text or after a non-word, non-@ char, so
   an email (a@b) and @@ stay plain. The name
   starts and ends alphanumeric, with - and _
   inside, matching agent ids like ui-19; a
   trailing hyphen or full stop stays plain. */
(function (root) {
  'use strict';

  var RE = /(^|[^A-Za-z0-9_@])@([A-Za-z0-9](?:[A-Za-z0-9_-]*[A-Za-z0-9])?)/g;

  /* text: message body. Returns segments
     [{text, mention}] covering the whole input
     in order; non-string yields []. */
  function segments(text) {
    if (typeof text !== 'string') return [];
    var out = [], last = 0, m;
    RE.lastIndex = 0;
    while ((m = RE.exec(text))) {
      var at = m.index + m[1].length;
      if (at > last) out.push({ text: text.slice(last, at), mention: false });
      out.push({ text: '@' + m[2], mention: true });
      last = at + 1 + m[2].length;
    }
    if (last < text.length)
      out.push({ text: text.slice(last), mention: false });
    return out;
  }

  var api = { segments: segments };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcMentionHighlightUi19 = api;
})(typeof window !== 'undefined' ? window : globalThis);
