/* send-settle UI component (ui-10).
   Pure decision: what a successful send may clear
   once its POST resolves. No fetch, DOM, globals,
   inline styles, raw colours or emoji.
   Why: PAGE send() used to clear unconditionally
   after the await -- delete drafts[room],
   body.value='', clearReply(). Text typed while
   the POST was in flight was wiped on success,
   and switching rooms mid-send deleted the new
   room's draft, cleared its restored composer and
   dropped its reply target, even though the sent
   message belonged to the old room. Now send()
   captures sentRoom/sentBody/sentReply up front
   and success settles only what is still exactly
   what was sent. */
(function (root) {
  'use strict';

  /* state: {sentRoom, sentBody, sentReply, room,
     body, draft, replyTo} -- sent* captured when
     the send started, the rest read when it
     resolves; draft is drafts[sentRoom].
     Returns {clearComposer, deleteDraft,
     clearReply, scroll, reason}:
     - clearComposer only in the sent room with
       the composer still holding the sent text,
       so mid-send typing survives;
     - deleteDraft in the sent room (the saved
       entry there is stale, leaving re-saves the
       live composer) or, after a room switch,
       only when the saved draft still equals the
       sent text -- an edit made before leaving
       stays as that room's draft;
     - clearReply only in the sent room with the
       reply target unchanged, so a reply picked
       mid-send is kept;
     - scroll (force to latest) only in the sent
       room, never yanking a room switched to.
     Unknown shapes settle nothing. */
  function decideSendSettle(state) {
    state = state || {};
    if (!state.sentRoom || typeof state.sentBody !== 'string') {
      return { clearComposer: false, deleteDraft: false,
        clearReply: false, scroll: false, reason: 'unknown' };
    }
    var sameRoom = state.room === state.sentRoom;
    var clearComposer = sameRoom && state.body === state.sentBody;
    return {
      clearComposer: clearComposer,
      deleteDraft: sameRoom || state.draft === state.sentBody,
      clearReply: sameRoom && state.replyTo === state.sentReply,
      scroll: sameRoom,
      reason: !sameRoom ? 'switched-room'
        : clearComposer ? 'settled' : 'kept-edit'
    };
  }

  var api = { decideSendSettle: decideSendSettle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcSendSettle = api;
})(typeof window !== 'undefined' ? window : globalThis);
