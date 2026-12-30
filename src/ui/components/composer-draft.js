/* composer-draft UI component (ui-07).
   Pure decision: per-room composer drafts in, the
   draft to show after a room switch out. No DOM,
   fetch, storage, colours or emoji.
   Why: PAGE pick() switched rooms but left the
   composer text (and the reply target) untouched,
   so a half-typed draft silently carried into the
   new room and could be sent to the wrong place.
   Now each room keeps its own draft in memory:
   leaving a room saves its text, entering a room
   restores that room's text or an empty composer,
   and the reply target is cleared by the caller on
   a real switch so a reply id never leaks across
   rooms. Drafts are memory-only by design: a page
   reload starts empty, nothing is persisted. */
(function (root) {
  'use strict';

  /* opts: {drafts, fromRoom, toRoom, current}.
     Returns {drafts, value, changed}: drafts is a
     fresh null-prototype map (a room literally named
     __proto__ is an ordinary key, never a prototype
     write), value is the composer text for toRoom,
     changed says whether a real switch happened.
     Same-room and invalid switches are a no-op that
     keeps current text. A non-string current counts
     as empty; an empty draft deletes its entry, a
     whitespace draft is kept verbatim. Non-string
     saved entries are dropped, never shown. */
  function swapDraft(opts) {
    opts = opts || {};
    var next = Object.create(null);
    var saved = (opts.drafts && typeof opts.drafts === 'object')
      ? opts.drafts : {};
    Object.keys(saved).forEach(function (room) {
      if (typeof saved[room] === 'string' && saved[room] !== '') {
        next[room] = saved[room];
      }
    });
    var current = typeof opts.current === 'string' ? opts.current : '';
    var from = opts.fromRoom;
    var to = opts.toRoom;
    if (typeof from !== 'string' || from === '' ||
        typeof to !== 'string' || to === '' || from === to) {
      return { drafts: next, value: current, changed: false };
    }
    if (current !== '') next[from] = current;
    else delete next[from];
    return {
      drafts: next,
      value: typeof next[to] === 'string' ? next[to] : '',
      changed: true
    };
  }

  var api = { swapDraft: swapDraft };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcComposerDraft = api;
})(typeof window !== 'undefined' ? window : globalThis);
