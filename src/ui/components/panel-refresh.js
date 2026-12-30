/* panel-refresh UI component (ui-06).
   Pure decision: previous/next rendered side-panel
   HTML in, render/keep verdict out. No DOM, fetch,
   globals, colours or emoji.
   Why: ui-05 stopped the message log reassigning its
   innerHTML on an unchanged 3s poll, but the side
   panels kept doing it -- tasks/orders every 3s,
   rooms and agents every 15s. An unchanged poll
   wiped a text selection being copied out of an
   order or task and dropped keyboard focus from a
   room button to the body, although nothing new
   had arrived. Keeping the live DOM when the
   rendered HTML is identical preserves selection
   and focus; any real change (new task, room
   switch changing the active row or the order-card
   room footer, roster change) changes the HTML and
   renders as before. Unlike the log there is no
   skeleton/error placeholder to render over: the
   initial loading markup is replaced on the first
   render because nothing has rendered yet. */
(function (root) {
  'use strict';

  /* opts: {previousHtml, nextHtml}. Returns 'render'
     or 'keep'. A non-string nextHtml keeps the
     current panel: a bad render must never blank a
     panel the reader already has. A non-string
     previousHtml (nothing rendered yet) always
     renders, so the loading markup never sticks. */
  function decidePanelRefresh(opts) {
    opts = opts || {};
    if (typeof opts.nextHtml !== 'string') return 'keep';
    if (typeof opts.previousHtml !== 'string') return 'render';
    return opts.previousHtml === opts.nextHtml ? 'keep' : 'render';
  }

  var api = { decidePanelRefresh: decidePanelRefresh };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcPanelRefresh = api;
})(typeof window !== 'undefined' ? window : globalThis);
