/* load-settle UI component (ui-11).
   Pure decision: whether a finished message load
   may still render. No fetch, DOM, globals,
   inline styles, raw colours or emoji.
   Why: PAGE load() captured nothing, so it
   fetched the room at call time but rendered
   unconditionally after the await. Switching
   rooms mid-flight painted the old room's
   messages into the new room, set logRoom,
   pillRoom and seenMaxId from old-room data
   (corrupting the new-messages baseline), and
   polluted msgMap so reply quotes resolved
   against the wrong room; a stale failure
   painted its error over the new room's
   skeleton, and two same-room loads resolving
   out of order let the older poll overwrite
   the fresher render. Now load() captures
   reqRoom/reqSeq up front and a result settles
   only while it is still the latest load for
   the room still on screen. ui-13 reuses the
   same decision for the tasks panel:
   loadTasks() captures tasksRoom/tasksReqSeq
   against its own tasksSeq counter, so a
   stale tasks fetch cannot paint the old
   room's tasks under the new room. ui-14
   reuses it for the rooms panel
   (roomsRoom/roomsReqSeq against roomsSeq);
   the global agents panel takes only the
   superseded half (agentsReqSeq against
   agentsSeq), since pick() does not reload
   it and a room discard would strand it. */
(function (root) {
  'use strict';

  /* state: {requestedRoom, requestedSeq, room,
     latestSeq} -- requested* captured when the
     load started, the rest read when it
     resolves; seq is a per-page load counter,
     latestSeq the newest load started.
     Returns {apply, reason}:
     - apply only in the requested room while
       this load is still the latest one;
     - a room switch discards even the latest
       load (its data belongs to the old room);
     - a superseded load discards even in the
       same room (a fresher load owns the log).
     Unknown shapes apply nothing: a load that
     cannot prove it is current must never
     paint over what the reader already has. */
  function decideLoadSettle(state) {
    state = state || {};
    if (!state.requestedRoom ||
        typeof state.requestedSeq !== 'number' ||
        typeof state.latestSeq !== 'number' ||
        state.requestedSeq < 1 ||
        state.latestSeq < state.requestedSeq) {
      return { apply: false, reason: 'unknown' };
    }
    if (state.room !== state.requestedRoom) {
      return { apply: false, reason: 'switched-room' };
    }
    if (state.requestedSeq !== state.latestSeq) {
      return { apply: false, reason: 'superseded' };
    }
    return { apply: true, reason: 'current' };
  }

  var api = { decideLoadSettle: decideLoadSettle };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcLoadSettle = api;
})(typeof window !== 'undefined' ? window : globalThis);
