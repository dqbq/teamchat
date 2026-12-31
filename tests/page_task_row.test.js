'use strict';
/* PAGE task-row wiring guard (design-09): design-09 staged
   src/design/task-row.css is now wired into the live PAGE
   Engineer tasks in teamserver.c, following ui-02
   composer-reply / design-08 room-list / design-07
   task-panel / design-10 room-row / design-01 agent-row
   pattern. Owner orders keep order-card; engineer rows stay
   plain, status is muted words, never a badge or colour
   alone. Adaptations pinned here: row background uses
   --tc-surface-raised (old .item PAGE colour) because staged
   --tc-surface aliases the card background; min-height is
   the staged --tc-row-min value as a literal until
   tokens.css loads. Pivot note: my first slice this round
   wired agent-row, but design-01 1a44f4b landed it in
   parallel, so that duplicate was dropped. (Day-divider was
   staged then: /api/messages carries no date; design-03
   wired it from /api/message-times, none faked.)
   Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/task-row.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup: engineer task row carries staged classes,
// agent/status/task in staged spans, full line as aria-label,
// escaping intact; agentless line keeps __task only
assert(page.includes(`'<div class="tc-task-row" aria-label="'+` +
  `esc(p.a+', '+p.s+': '+p.x)+'" title="'+` +
  `esc(tkTitle(p.a,p.s,p.x))+'">`),
  'task row missing tc-task-row/aria-label wiring');
assert(page.includes(`"><span class="tc-task-row__agent" title="'+esc(taTitle(p.a))+'">'+esc(p.a)+'</span>`),
  'task agent not in __agent span');
assert(page.includes(`'<span class="tc-task-row__status" title="'+esc(tsTitle(p.s))+'">'+esc(p.s)+'</span>'`),
  'task status not in __status span');
assert(page.includes(`+'<span class="tc-task-row__task" title="'+esc(ttxTitle(p.x))+'">'+esc(p.x)+'</span></div>`),
  'task text not in __task span');
assert(page.includes(`:'<div class="tc-task-row">` +
  `<span class="tc-task-row__task" title="'+esc(ttxTitle(p.x))+'">'+esc(p.x)+'</span></div>'`),
  'agentless task line lost __task fallback');
// status is words, not the old badge-ish .st chip; day
// divider landed in design-03's slice on real
// /api/message-times data (guarded there), never faked here
assert(!page.includes('<span class=st>'), 'old .st status chip remains');
assert(page.includes(`txt('/api/message-times?room='`),
  'day divider present without its real date-data endpoint');

// PAGE style wires the staged selectors
for (const sel of ['.tc-task-row{display:flex;align-items:baseline;' +
                     'flex-wrap:wrap',
                   'min-height:48px',
                   'background:var(--tc-surface-raised)',
                   '.tc-task-row__agent{flex:0 1 auto;min-width:0;' +
                     'overflow:hidden;text-overflow:ellipsis;' +
                     'white-space:nowrap;font-weight:600}',
                   '.tc-task-row__status{flex:0 0 auto;' +
                     'color:var(--tc-text-muted);',
                   '.tc-task-row__task{flex:1 1 160px;min-width:0;' +
                     'overflow-wrap:anywhere;white-space:pre-wrap}',
                   '@media(max-width:560px){.tc-task-row{',
                   'prefers-reduced-motion:reduce){.tc-task-row{',
                   'forced-colors:active){.tc-task-row{']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// staged file still defines the same contract (no drift by copy)
for (const cls of ['tc-task-row', 'tc-task-row__agent',
                   'tc-task-row__status', 'tc-task-row__task']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}
assert(tokens.includes('--tc-row-min: 48px'),
  'staged row-min token drifted from PAGE literal');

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

// behaviour identical: tasks endpoint, orders split, panel;
// prior wiring intact
assert(page.includes(`txt('/api/tasks?room='+encodeURIComponent(tasksRoom))`),
  'loadTasks endpoint changed');
assert(page.includes(`let ord=ps.filter(p=>p.a=='brainGAS'),` +
  `tsk=ps.filter(p=>p.a!='brainGAS')`),
  'orders/tasks split changed');
assert(page.includes('<div id=tasks class=tc-task-panel title=\'Task panel: 0 orders, 0 tasks\'>'),
  'task-panel wiring lost');
assert(page.includes('<article class="tc-order-card"'),
  'order-card wiring lost');
assert(page.includes('class="tc-agent-row"'),
  'agent-row wiring lost');
assert(page.includes('class="room tc-room-row'),
  'room-row wiring lost');
assert(page.includes("<section class='card tc-room-list'"),
  'room-list wiring lost');
assert(page.includes('<div class="tc-reply-bar tc-composer-reply" '),
  'composer-reply wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-task-row-ok');
