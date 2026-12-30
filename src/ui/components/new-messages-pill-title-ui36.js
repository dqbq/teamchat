/* new-messages-pill-title UI
   component (ui-36). Pure
   formatter: unseen count in,
   pill button title out. No
   DOM, fetch, globals, colours
   or emoji. Why: ui-34 titled
   the Send button and ui-35
   the reply-bar Cancel button,
   but the new-messages pill
   showed nothing on hover, so
   its count and jump action
   were only in its aria-label.
   PAGE now puts this label
   only in the pill button
   title: the visible pill,
   aria-label, CSS and layout
   are unchanged (owner #1566
   design gate). Malformed or
   non-positive counts yield
   no title: a faked unseen
   count is worse than none. */
(function (root) {
  'use strict';

  /* count: unseen arrivals.
     Singular, plural and the
     pill's own 99+ cap, so the
     title never disagrees with
     the visible count. */
  function newMessagesPillTitle(count) {
    if (!Number.isInteger(count) || count <= 0) return '';
    var shown = count > 99 ? '99+' : String(count);
    return shown + (count === 1 ? ' new message' : ' new messages') +
      ', jump to latest';
  }

  var api = { newMessagesPillTitle: newMessagesPillTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcNewMessagesPillTitleUi36 = api;
})(typeof window !== 'undefined' ? window : globalThis);
