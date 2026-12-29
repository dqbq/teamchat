/* empty/loading state component (design-02, design-05 #538 next slice).
   Pure renderer: state in, escaped HTML out. Covers the three states a
   panel can be in before real content exists, so an empty room, a slow
   load and a failed load never look the same. No fetch, DOM, globals,
   inline styles, raw colours or emoji; icons are custom-built inline
   SVG in currentColor. Same input, same output. PAGE wiring is a later
   slice; class contract: .tc-empty-state--{empty,loading,error} with
   __icon/__title/__body/__action children, styled from design tokens. */
(function (root) {
  'use strict';
  var KINDS = {
    empty: 'empty', idle: 'empty', none: 'empty',
    loading: 'loading', pending: 'loading', busy: 'loading',
    error: 'error', failed: 'error', failure: 'error'
  };
  var DEFAULTS = {
    empty: { title: 'Nothing here yet', body: 'When something arrives, it will show up here.' },
    loading: { title: 'Loading', body: 'Please wait a moment.' },
    error: { title: 'Could not load', body: 'Something went wrong. Try again.' }
  };
  /* Custom-built icons, stroke currentColor so token colour drives them.
     Loading is a spinner arc; its rotation belongs to CSS so
     prefers-reduced-motion can stop it (design-09 accessibility layer). */
  var ICONS = {
    empty: '<rect x="3" y="5" width="18" height="14" rx="2" fill="none" stroke="currentColor" stroke-width="1.6"/><path d="M3 10h6l1.5 2h3L15 10h6" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linejoin="round"/>',
    loading: '<circle cx="12" cy="12" r="8.5" fill="none" stroke="currentColor" stroke-width="1.6" opacity="0.35"/><path d="M20.5 12a8.5 8.5 0 0 0-8.5-8.5" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round"/>',
    error: '<path d="M12 4 21 19.5H3z" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linejoin="round"/><path d="M12 10v4.5" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"/><circle cx="12" cy="17.2" r="1" fill="currentColor"/>'
  };
  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function normalizeEmptyStateKind(raw) {
    if (raw == null) return null;
    return KINDS[String(raw).trim().toLowerCase()] || null;
  }
  /* opts: {kind, title, body, action, actionLabel}. Unknown kind renders
     '' so callers can render unconditionally once content exists. The
     action button appears only with an identifier-safe action name and a
     label; the caller owns the click handler via data-action. */
  function renderEmptyState(opts) {
    opts = opts || {};
    var kind = normalizeEmptyStateKind(opts.kind);
    if (!kind) return '';
    var title = opts.title ? String(opts.title) : DEFAULTS[kind].title;
    var body = opts.body ? String(opts.body) : DEFAULTS[kind].body;
    var action = opts.action ? String(opts.action) : '';
    var actionLabel = opts.actionLabel ? String(opts.actionLabel) : '';
    var role = kind === 'error' ? 'alert' : 'status';
    var live = kind === 'error' ? 'assertive' : 'polite';
    var html = '<div class="tc-empty-state tc-empty-state--' + kind + '" role="' + role +
      '" aria-live="' + live + '"' + (kind === 'loading' ? ' aria-busy="true"' : '') +
      ' data-state="' + kind + '">' +
      '<svg class="tc-empty-state__icon' + (kind === 'loading' ? ' tc-empty-state__icon--spin' : '') +
      '" viewBox="0 0 24 24" aria-hidden="true" focusable="false">' + ICONS[kind] + '</svg>' +
      '<p class="tc-empty-state__title">' + esc(title) + '</p>' +
      '<p class="tc-empty-state__body">' + esc(body) + '</p>';
    if (/^[a-z][a-z0-9-]*$/.test(action) && actionLabel) {
      html += '<button type="button" class="tc-empty-state__action" data-action="' +
        esc(action) + '">' + esc(actionLabel) + '</button>';
    }
    return html + '</div>';
  }
  var api = { normalizeEmptyStateKind: normalizeEmptyStateKind, renderEmptyState: renderEmptyState };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  root.TcEmptyState = api;
})(typeof window !== 'undefined' ? window : globalThis);
