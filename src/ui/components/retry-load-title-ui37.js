/* retry-load-title UI component
   (ui-37). Pure formatter: the
   empty-state kind in, Retry
   button title/aria-label out.
   No DOM, fetch, globals,
   colours or emoji. Why: ui-34
   titled Send, ui-35 Cancel and
   ui-36 the new-messages pill,
   but the error-state Retry
   button -- the only button
   left with neither title nor
   aria-label -- showed just
   "Retry" on hover, never
   saying what it retries. PAGE
   now puts this label only in
   the Retry button title and
   aria-label: the visible
   button, CSS and layout are
   unchanged (owner #1566
   design gate). Only the error
   state earns the label; any
   other kind yields no title,
   so a retry is never claimed
   where none is offered. */
(function (root) {
  'use strict';

  /* state: empty-state kind.
     Only 'error' shows Retry. */
  function retryLoadTitle(state) {
    return state === 'error'
      ? 'Retry loading messages' : '';
  }

  var api = { retryLoadTitle: retryLoadTitle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRetryLoadTitleUi37 = api;
})(typeof window !== 'undefined' ? window : globalThis);
