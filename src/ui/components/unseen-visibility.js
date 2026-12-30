/* unseen-visibility UI component (ui-12).
   Pure decision: how a settled message load
   updates the unseen count and autoscroll.
   No fetch, DOM, globals, inline styles, raw
   colours or emoji.
   Why: PAGE load() treated a hidden tab parked
   at the bottom as reading, so arrivals while
   the owner was on another tab cleared the
   unseen count and autoscrolled unseen. The
   ui-01 title badge therefore stayed silent,
   and on return no pill waited -- the new
   messages were already scrolled past as if
   read. Polling itself must keep running, or
   nothing could ever count arrivals; what
   changes is only the settle decision. */
(function (root) {
  'use strict';

  function isCount(n) {
    return typeof n === 'number' && isFinite(n) &&
      Math.floor(n) === n && n >= 0;
  }

  /* state: {sameRoom, nearBottom, hidden,
     ownSend, fresh, unseen} -- sameRoom false
     means this load baselines a room switch or
     first paint, fresh counts same-room ids
     past the seen baseline, unseen is the count
     carried into this load. Returns
     {unseen, scrollToLatest, reason}:
     - baseline clears and scrolls, even hidden,
       so a background-opened tab lands at the
       latest message and history never counts;
     - own-send clears and scrolls, even if the
       tab hid mid-flight, so your own message
       never badges itself;
     - hidden arrivals accumulate and never
       autoscroll, feeding title badge and pill;
     - visible at the bottom clears and scrolls;
     - visible scrolled up accumulates, no scroll.
     Unknown shapes change nothing: a load that
     cannot prove its counts must not invent or
     erase unseen messages. */
  function decideUnseenArrival(state) {
    state = state || {};
    if (!isCount(state.fresh) || !isCount(state.unseen)) {
      return { unseen: isCount(state.unseen) ? state.unseen : 0,
        scrollToLatest: false, reason: 'unknown' };
    }
    if (!state.sameRoom) {
      return { unseen: 0, scrollToLatest: true, reason: 'baseline' };
    }
    if (state.ownSend) {
      return { unseen: 0, scrollToLatest: true, reason: 'own-send' };
    }
    if (state.hidden) {
      return { unseen: state.unseen + state.fresh,
        scrollToLatest: false, reason: 'hidden' };
    }
    if (state.nearBottom) {
      return { unseen: 0, scrollToLatest: true, reason: 'at-bottom' };
    }
    return { unseen: state.unseen + state.fresh,
      scrollToLatest: false, reason: 'scrolled-up' };
  }

  var api = { decideUnseenArrival: decideUnseenArrival };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcUnseenVisibility = api;
})(typeof window !== 'undefined' ? window : globalThis);
