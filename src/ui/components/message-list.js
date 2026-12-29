/* message-list UI component logic (ui-02).
   Pure incremental-append planner for PAGE incremental load
   (api-01 #537, since cursor): existing + incoming messages in,
   append plan out. No fetch, polling, DOM, globals written,
   inline styles, raw colours or emoji. Same input, same output.
   Append-only contract: existing messages are never removed,
   reordered or mutated; incoming messages already present (by id)
   or repeated inside the batch are dropped, so an overlapping
   since-cursor refetch cannot double-post. Scroll behaviour is
   NOT re-decided here: it reuses new-messages-pill decideScroll
   (injected, global TcNewMessagesPill, or sibling require). */
(function (root) {
  'use strict';

  function posInt(v) {
    var n = Number(v);
    return Number.isInteger(n) && n > 0 ? n : 0;
  }

  function asArray(v) {
    return Array.isArray(v) ? v : [];
  }

  /* Highest valid id in a message list, 0 when empty. This is the
     since cursor for the next incremental fetch. */
  function nextSince(messages) {
    var max = 0;
    asArray(messages).forEach(function (m) {
      var id = m ? posInt(m.id) : 0;
      if (id > max) max = id;
    });
    return max;
  }

  function resolveDecideScroll(injected) {
    if (typeof injected === 'function') return injected;
    if (root && root.TcNewMessagesPill &&
        typeof root.TcNewMessagesPill.decideScroll === 'function') {
      return root.TcNewMessagesPill.decideScroll;
    }
    if (typeof require === 'function' &&
        typeof module !== 'undefined' && module.exports) {
      try {
        return require('./new-messages-pill.js').decideScroll;
      } catch (e) {
        return null;
      }
    }
    return null;
  }

  /* opts: {existing, incoming, ownAgent, decideScroll,
            scrollTop, clientHeight, scrollHeight, threshold}
     Returns {append, appendedCount, duplicateCount, invalidCount,
              nextSince, scrollDecision}. append is sorted by id
     ascending; first occurrence of an id wins. */
  function planAppend(opts) {
    opts = opts || {};
    var existing = asArray(opts.existing);
    var seen = {};
    existing.forEach(function (m) {
      var id = m ? posInt(m.id) : 0;
      if (id) seen[id] = true;
    });

    var append = [];
    var duplicateCount = 0;
    var invalidCount = 0;
    asArray(opts.incoming).forEach(function (m) {
      var id = m ? posInt(m.id) : 0;
      if (!id) { invalidCount += 1; return; }
      if (seen[id]) { duplicateCount += 1; return; }
      seen[id] = true;
      append.push(m);
    });
    append.sort(function (a, b) { return posInt(a.id) - posInt(b.id); });

    var ownAgent = opts.ownAgent ? String(opts.ownAgent) : '';
    var ownMessage = !!ownAgent && append.some(function (m) {
      return m && String(m.agent || '') === ownAgent;
    });

    var decideScroll = resolveDecideScroll(opts.decideScroll);
    var scrollDecision = decideScroll ? decideScroll({
      newCount: append.length,
      ownMessage: ownMessage,
      scrollTop: opts.scrollTop,
      clientHeight: opts.clientHeight,
      scrollHeight: opts.scrollHeight,
      threshold: opts.threshold
    }) : 'none';

    return {
      append: append,
      appendedCount: append.length,
      duplicateCount: duplicateCount,
      invalidCount: invalidCount,
      nextSince: Math.max(nextSince(existing), nextSince(append)),
      scrollDecision: scrollDecision
    };
  }

  /* New list = existing (untouched, same order) + planned append.
     Inputs are never mutated. */
  function mergeAppend(existing, incoming, opts) {
    var plan = planAppend(Object.assign({}, opts || {}, {
      existing: existing,
      incoming: incoming
    }));
    return {
      messages: asArray(existing).concat(plan.append),
      append: plan.append,
      appendedCount: plan.appendedCount,
      duplicateCount: plan.duplicateCount,
      invalidCount: plan.invalidCount,
      nextSince: plan.nextSince,
      scrollDecision: plan.scrollDecision
    };
  }

  var api = {
    nextSince: nextSince,
    planAppend: planAppend,
    mergeAppend: mergeAppend
  };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcMessageList = api;
})(typeof window !== 'undefined' ? window : globalThis);
