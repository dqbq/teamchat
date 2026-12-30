/* room-pick UI component (ui-15).
   Pure decision: what picking a room may clear.
   No DOM, fetch, globals, inline styles, raw
   colours or emoji.
   Why: PAGE pick() cleared unseenNew on every
   pick, including clicking the room already on
   screen. Scrolled up with the new-messages
   pill showing, that click erased the pill and
   the ui-01 title badge although nothing had
   been read, and the reload it triggers cannot
   restore the count: seenMaxId already covers
   those messages, so fresh is 0. A real switch
   still clears -- the old room's unseen count
   must not badge the new room, whose load
   baselines fresh (ui-12). A same-room pick is
   only a refresh, so it preserves the count
   until the reader actually reaches the bottom
   (scroll/jumpLatest) or sends. */
(function (root) {
  'use strict';

  function isCount(n) {
    return typeof n === 'number' && isFinite(n) &&
      Math.floor(n) === n && n >= 0;
  }
  function isRoom(n) {
    return typeof n === 'string' && n.length > 0;
  }

  /* state: {currentRoom, pickedRoom, unseen}.
     Returns {switched, unseen, reason}:
     - a different picked room switches and
       clears unseen (baseline on load);
     - the current room again is a refresh and
       preserves unseen exactly;
     - unknown shapes switch nothing and
       preserve a provable count, so a malformed
       pick can neither invent nor erase unseen
       messages. */
  function decideRoomPick(state) {
    state = state || {};
    if (!isRoom(state.currentRoom) ||
        !isRoom(state.pickedRoom) ||
        !isCount(state.unseen)) {
      return { switched: false,
        unseen: isCount(state.unseen) ? state.unseen : 0,
        reason: 'unknown' };
    }
    if (state.pickedRoom === state.currentRoom) {
      return { switched: false, unseen: state.unseen,
        reason: 'same-room' };
    }
    return { switched: true, unseen: 0, reason: 'switch' };
  }

  var api = { decideRoomPick: decideRoomPick };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcRoomPick = api;
})(typeof window !== 'undefined' ? window : globalThis);
