'use strict';
/* PAGE day-divider wiring guard (design-03): design-04 staged
   src/design/day-divider.css is now wired into the live PAGE
   message log in teamserver.c, following ui-02 composer-reply
   / design-08 room-list / design-07 task-panel / design-10
   room-row / design-01 agent-row / design-11 message-meta /
   design-09 task-row / design-04 message-actions / ui-01
   room-header pattern. Real date data only: load() fetches
   /api/message-times (c-eng-06, UTC ISO) beside /api/messages
   and groups by the viewer's local calendar day, so a UTC
   evening never splits a Dhaka day; a message with no or
   malformed time gets no divider and none is faked. Label is
   Today/Yesterday/a locale date, words first, separator role
   with aria-label, escaping intact. Adaptation pinned here:
   label pill uses --tc-surface-raised (old .m PAGE colour)
   because staged --tc-surface aliases the card background.
   Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/day-divider.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live data path: both endpoints fetched for reqRoom (ui-11
// load-settle capture), times parsed by id,
// local-day grouping, divider only on a real day change
assert(page.includes(`txt('/api/messages?room='+encodeURIComponent(reqRoom))`),
  'messages endpoint changed');
assert(page.includes(
  `txt('/api/message-times?room='+encodeURIComponent(reqRoom))`),
  'message-times endpoint not fetched');
assert(page.includes(`times[parseInt(l.slice(1,sp))]=l.slice(sp+1)`),
  'message-times lines not parsed by id');
assert(page.includes('function dayKeyOf(iso){let d=new Date(iso);' +
  `return isNaN(d)?'':d.getFullYear()+'-'+d.getMonth()+'-'+d.getDate()}`),
  'local-day key missing or malformed time not rejected');
assert(page.includes(`if(k&&k!=prev){prev=k;let lab=dayLabel(iso);`),
  'divider not gated on a real local-day change');
assert(page.includes(`return 'Today'`) &&
       page.includes(`return 'Yesterday'`) &&
       page.includes('toLocaleDateString'),
  'day label words missing');
// live markup: staged contract, separator role, escaped label
assert(page.includes(`div='<div class="tc-day-divider" ` +
  `role="separator" aria-label="'+esc(lab)+'" ` +
  `title="'+esc(ddTitle(lab))+'">` +
  `<span class="tc-day-divider__label" ` +
  `title="'+esc(ddlTitle(lab))+'">'+esc(lab)+'</span></div>'`),
  'day divider markup missing tc-day-divider/__label wiring');
assert(page.includes(`return div+'<div class="m tc-msg`),
  'divider not rendered before its message row');

// PAGE style wires the staged selectors, token-only
for (const sel of ['.tc-day-divider{display:flex;align-items:center;' +
                     'gap:var(--tc-space-3);min-width:0;' +
                     'margin-block:var(--tc-space-4);' +
                     'color:var(--tc-text-muted)',
                   ".tc-day-divider::before,.tc-day-divider::after{" +
                     "content:'';flex:1 1 auto;" +
                     'min-width:var(--tc-space-4);' +
                     'border-top:1px solid var(--tc-border)}',
                   '.tc-day-divider__label{flex:0 1 auto;min-width:0;',
                   'background:var(--tc-surface-raised)',
                   'border-radius:var(--tc-badge-radius)',
                   'font-variant-numeric:tabular-nums;font-weight:600}',
                   '@media(max-width:560px){.tc-day-divider{',
                   'prefers-reduced-motion:reduce){.tc-day-divider,',
                   'forced-colors:active){.tc-day-divider{']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// non-interactive: no cursor/focus/tabindex on the divider
assert(!/\.tc-day-divider\{[^}]*cursor/.test(page),
  'day divider must stay non-interactive');
// staged file still defines the same contract (no drift by copy)
for (const cls of ['tc-day-divider', 'tc-day-divider__label']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}

// every token PAGE rules use is defined in PAGE :root and is a
// real tokens.css token name (no invented tokens/colours)
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
  assert(tokens.includes(m[1] + ':'),
    'token not in tokens.css: ' + m[1]);
}

// prior wiring intact, log not a live region
assert(page.includes('<header class="tc-msg__head" title="' + `'+esc(mhTitle(m.a,m.id))+'">`),
  'message-meta wiring lost');
assert(page.includes('class="rep tc-msg__action tc-msg__action--reply"'),
  'message-actions wiring lost');
assert(page.includes('<div class=tc-room-header>'),
  'room-header wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-day-divider-ok');
