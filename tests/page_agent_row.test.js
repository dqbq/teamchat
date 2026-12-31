'use strict';
/* PAGE agent-row wiring guard (design-01): design-07 staged
   src/design/agent-row.css is now wired into the live PAGE
   Agents panel in teamserver.c, following ui-02 composer-reply
   / design-08 room-list / design-07 task-panel / design-10
   room-row pattern. /api/agents lines are "name (role)" only,
   so rows render __name/__role spans + aria-label from that
   real data, escaping preserved. Adaptations pinned here:
   __status/__last and --working/--waiting/--asking stay staged
   until the API carries status/last-active (no fake status);
   staged --tc-surface aliases the card background, so rows use
   --tc-surface-raised (old .item PAGE colour); min-height is
   the staged --tc-agent-row-h value as a literal until
   tokens.css loads. Static guard; CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/agent-row.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup: row carries staged class, name/role spans,
// aria-label from real name+role, both escaped
assert(page.includes(`'<div class="tc-agent-row" aria-label="'+esc(n+(r?', '+r:''))+'` +
  `" title="'+esc(agTitle(n,r))+'">` +
  `<span class="tc-agent-row__name" title="'+esc(arnTitle(n))+'">'+esc(n)+'</span>'`),
  'agent row missing tc-agent-row/__name wiring');
assert(page.includes(`'<span class="tc-agent-row__role" title="'+esc(arTitle(r))+'">'+esc(r)+'</span>'`),
  'agent role not in __role span');
assert(page.includes(`let i=l.lastIndexOf(' (');`),
  'name (role) line parsing lost');
// no fake status/last-active without API data
for (const fake of ['tc-agent-row__status', 'tc-agent-row__last',
                    'tc-agent-row--working', 'tc-agent-row--waiting',
                    'tc-agent-row--asking']) {
  assert(!page.includes(fake), 'fake agent data rendered: ' + fake);
}

// PAGE style wires the staged selectors
for (const sel of ['.tc-agent-row{display:flex;align-items:center',
                   'background:var(--tc-surface-raised);' +
                     'border:1px solid var(--tc-border);' +
                     'border-radius:var(--tc-radius-md)',
                   '.tc-agent-row__name{flex:1 1 auto;min-width:0;' +
                     'overflow:hidden;white-space:nowrap;' +
                     'text-overflow:ellipsis;font-weight:600}',
                   '.tc-agent-row__role{flex:0 1 auto;min-width:0;',
                   'color:var(--tc-text-muted);' +
                     'font-size:var(--tc-font-size-sm)}']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
for (const decl of ['min-height:48px',
                    '@media(max-width:560px){.tc-agent-row__role{display:none}}',
                    'prefers-reduced-motion:reduce){.tc-agent-row{',
                    'forced-colors:active){.tc-agent-row{']) {
  assert(page.includes(decl), 'PAGE CSS missing ' + decl);
}
// staged file still defines the same contract (no drift by copy)
for (const cls of ['tc-agent-row', 'tc-agent-row__name',
                   'tc-agent-row__role', 'tc-agent-row__status']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}
assert(tokens.includes('--tc-agent-row-h: 48px'),
  'tokens.css agent-row height drifted from PAGE literal');

// every token PAGE rules use is defined in PAGE :root and is a
// real tokens.css token name (no invented tokens)
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
  assert(tokens.includes(m[1] + ':'),
    'token not in tokens.css: ' + m[1]);
}

// behaviour identical: endpoint, empty fallback, prior wiring
assert(page.includes(`txt('/api/agents')`), 'loadAgents endpoint changed');
assert(page.includes(`'<span class=empty>no agents api yet</span>'`),
  'agents empty fallback lost');
assert(page.includes('<div class="tc-reply-bar tc-composer-reply" '),
  'composer-reply wiring lost');
assert(page.includes("<section class='card tc-room-list'"),
  'room-list wiring lost');
assert(page.includes('<div id=tasks class=tc-task-panel title=\'Task panel: 0 orders, 0 tasks\'>'),
  'task-panel wiring lost');
assert(page.includes('class="room tc-room-row'),
  'room-row wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-agent-row-ok');
