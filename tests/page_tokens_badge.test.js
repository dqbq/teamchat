'use strict';
/* PAGE tokens + badge wiring guard (design-06): tokens.css
   PAGE load completed to the full registry and badge.css
   (design-02 staged) status modifiers wired into PAGE order
   cards, following ui-02/design-08/07/10/01/11/09/04/ui-01
   pattern. Every semantic/component token name in
   src/design/tokens.css must now be defined in PAGE :root
   (primitives --tc-color-* stay private to tokens.css), and
   PAGE must invent no token of its own. Adaptations pinned:
   semantic colours alias the existing PAGE palette, status/
   unread carry resolved tokens.css primitive values, light
   scheme stays staged (PAGE base is raw-hex dark), badge
   __icon stays staged (no icon invented). Modifier comes
   from the real task status; unknown status = plain badge,
   label text always present, never colour alone. Static
   guard; CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const staged = fs.readFileSync('src/design/badge.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// full registry parity: tokens.css names == PAGE :root names
const names = (text) => [...new Set(
  [...text.matchAll(/(--tc-[a-z0-9-]+)\s*:/g)].map((m) => m[1]))];
const registry = names(tokens).filter((n) => !n.startsWith('--tc-color-'));
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
const pageNames = names(root[1]);
for (const n of registry) {
  assert(pageNames.includes(n), 'tokens.css token not in PAGE :root: ' + n);
}
for (const n of pageNames) {
  assert(registry.includes(n), 'PAGE invents token not in tokens.css: ' + n);
}
// every token PAGE rules use is defined in PAGE :root
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
}
// status/unread carry resolved tokens.css values; reduced
// motion and forced-colors token overrides load too
for (const decl of ['--tc-status-received-fg:#ffd970',
                    '--tc-status-received-border:#a67c1a',
                    '--tc-status-working-fg:#8ec5ff',
                    '--tc-status-working-border:#2f6fbe',
                    '--tc-status-done-fg:#7ee787',
                    '--tc-status-done-border:#2e7d3b',
                    '--tc-row-min:48px', '--tc-agent-row-h:48px',
                    '--tc-sidebar-w:260px', '--tc-motion-pulse:1.6s']) {
  assert(root[1].includes(decl), 'PAGE :root missing ' + decl);
}
assert(page.includes('@media(prefers-reduced-motion:reduce)' +
  '{:root{--tc-motion-badge:0ms;--tc-motion-pulse:0s}}'),
  'reduced-motion token override missing');
assert(page.includes('--tc-unread-border:currentColor'),
  'forced-colors token override missing');
// light scheme stays staged until PAGE base leaves raw hex
assert(!page.includes('prefers-color-scheme'),
  'light scheme wired before PAGE base migration');

// badge staged contract still exists, PAGE wires it
for (const cls of ['tc-badge', 'tc-badge__label', 'tc-badge--received',
                   'tc-badge--working', 'tc-badge--done']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
  assert(page.includes('.' + cls), 'PAGE CSS missing .' + cls);
}
for (const sel of ['.tc-badge--received{color:var(--tc-status-received-fg)',
                   '.tc-badge--working{color:var(--tc-status-working-fg)',
                   '.tc-badge--done{color:var(--tc-status-done-fg)']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// icon stays staged, not half-wired with an invented glyph
assert(!page.includes('tc-badge__icon'),
  'badge icon wired outside its own slice');
// modifier from real status only, unknown = plain badge
assert(page.includes("let bmod=s=>({order:'received',received:'received'," +
  "working:'working',done:'done'}[s]||'');"),
  'bmod status map missing');
assert(page.includes(`'<span class="tc-badge'+(bmod(p.s)?' tc-badge--'` +
  `+bmod(p.s):'')+'" title="'+esc(obTitle(badge(p.s)))+'">` +
  `<span class="tc-badge__label" title="'` +
  `+esc(oblTitle(badge(p.s)))+'">'` +
  `+esc(badge(p.s))+'</span></span></header>'`),
  'badge markup with modifier/label missing');
assert(page.includes("order:'Order received'"),
  'badge label map changed');

// behaviour identical: endpoints and prior wiring intact
assert(page.includes(`txt('/api/tasks?room='`), 'tasks endpoint changed');
assert(page.includes('<div class=tc-room-header>'),
  'room-header wiring lost');
assert(page.includes('<div class="tc-msg__actions">'),
  'message-actions wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-tokens-badge-ok');
