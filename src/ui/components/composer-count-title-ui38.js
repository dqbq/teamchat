/* composer-count-title UI
   component (ui-38). Pure
   formatter: encoded payload
   length in, count title out.
   No DOM, fetch, globals,
   colours or emoji. Why: ui-33
   titled the draft input and
   ui-34 the Send button, but
   the count itself showed only
   "N / 8192" with no title, so
   hover never spelled out the
   room left or the overage.
   PAGE now puts this label
   only in the count span
   title: the visible count,
   aria-describedby, CSS and
   layout are unchanged (owner
   #1566 design gate). Malformed
   lengths yield no title: a
   faked remaining count is
   worse than none. */
(function (root) {
  'use strict';

  /* n: encoded payload length,
     the same unit updateCount
     measures against 8192. */
  function composerCountTitle(n) {
    if (!Number.isInteger(n) || n < 0) return '';
    if (n > 8192) return (n - 8192) +
      (n - 8192 === 1 ? ' character' : ' characters') +
      ' over the 8192 limit';
    return (8192 - n) +
      (8192 - n === 1 ? ' character' : ' characters') +
      ' remaining';
  }

  var api = { composerCountTitle: composerCountTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcComposerCountTitleUi38 = api;
})(typeof window !== 'undefined' ? window : globalThis);
