/* composer-presence UI component (ui-16).
   Pure decision: composer facts in, presence state
   out. No DOM, fetch, globals, colours or emoji.
   Why (owner #1566, proof piece #1573): the main
   screen composer always looked ready -- Send sat
   enabled and accent-filled with an empty draft,
   and clicking it did nothing at all, while a
   successful click-send dropped keyboard focus
   when the button disabled mid-flight. Presence
   now has one named state the PAGE mirrors onto
   the composer row (data-state) for design-22's
   visual layer to style: empty, ready, over or
   sending. Send is enabled only in ready, so the
   primary action lights up exactly when it can
   act. Whitespace stays ready (ui-08 pinned that
   behaviour); unknown state is empty, never ready.
   Sending wins over over, over wins over ready:
   the most blocking truth is the one shown. */
(function (root) {
  'use strict';

  /* opts: {value, over, sending}. Returns
     {state, sendDisabled, ariaBusy}. ariaBusy is
     true only while a send is really in flight. */
  function decideComposerPresence(opts) {
    opts = opts || {};
    if (opts.sending) {
      return { state: 'sending', sendDisabled: true,
               ariaBusy: true };
    }
    if (opts.over) {
      return { state: 'over', sendDisabled: true,
               ariaBusy: false };
    }
    if (typeof opts.value !== 'string' ||
        opts.value === '') {
      return { state: 'empty', sendDisabled: true,
               ariaBusy: false };
    }
    return { state: 'ready', sendDisabled: false,
             ariaBusy: false };
  }

  var api = { decideComposerPresence: decideComposerPresence };
  if (typeof module !== 'undefined' && module.exports) {
    module.exports = api;
  }
  root.TcComposerPresence = api;
})(typeof window !== 'undefined' ? window : globalThis);
