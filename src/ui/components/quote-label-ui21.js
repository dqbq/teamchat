/* quote-label UI component (ui-21).
   Pure formatter: quoted agent/body (or the
   quoted id) in, full label out. No DOM,
   fetch, globals, colours or emoji.
   Why: the reply quote strip truncates the
   quoted body at 80 chars with no ellipsis
   and no way to read the rest -- a hover
   showed nothing and a screen reader heard
   a cut-off fragment with no context.
   PAGE now puts this label only in the
   quote span title and aria-label
   ("Replying to <agent>: <full body>"):
   visible text, CSS and layout unchanged
   (owner #1566 design gate). Missing or
   malformed input yields no label: a faked
   quote context would be worse than none. */
(function (root) {
  'use strict';

  /* agent/body: strings from the quoted
     message. Returns the full label, or ''
     when either is absent or not a string. */
  function quoteLabel(agent, body) {
    if (typeof agent !== 'string' || !agent) return '';
    if (typeof body !== 'string' || !body) return '';
    return 'Replying to ' + agent + ': ' + body;
  }

  /* id: quoted message id when the quoted
     message itself is not on screen.
     Positive integers only, else ''. */
  function quoteIdLabel(id) {
    if (!Number.isInteger(id) || id <= 0) return '';
    return 'Replying to message #' + id;
  }

  var api = { quoteLabel: quoteLabel,
              quoteIdLabel: quoteIdLabel };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcQuoteLabelUi21 = api;
})(typeof window !== 'undefined' ? window : globalThis);
