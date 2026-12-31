'use strict';
/* PAGE task-panel wiring guard (design-07): design-06 staged
   src/design/task-panel.css is now wired into the live PAGE in
   teamserver.c, following ui-02 composer-reply / design-08
   room-list pattern. #tasks is the panel shell; loadTasks
   renders orders/tasks sections only when non-empty, with real
   counts, and rows keep their own classes (tc-order-card /
   item). This guard pins that the wiring is real (classes in
   markup + selectors in PAGE style + every token used defined
   in PAGE and known to tokens.css), that order/task partition,
   escaping and empty state survive, that ui-01/ui-02/design-08
   PAGE wiring survives, and that golden page markers are
   unchanged. Static guard only; CI is judge. Colour tokens
   alias the PAGE palette until tokens.css itself loads. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/task-panel.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

// golden contract untouched: all page markers still served
for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup: #tasks is the panel shell with staged empty state
assert(page.includes('<div id=tasks class=tc-task-panel title=\'Task panel: 0 orders, 0 tasks\'>' +
  '<span class=tc-task-panel__empty>'),
  'tasks mount missing tc-task-panel shell/empty');

// sections rendered from real partition + real counts, headings
// carry the kind in words, counts aria-hidden (3s refresh)
assert(page.includes(`sec('orders','Owner orders',ord.length,oh)`),
  'orders section not rendered from ord partition');
assert(page.includes(`sec('tasks','Engineer tasks',tsk.length,th)`),
  'tasks section not rendered from tsk partition');
assert(page.includes('class="tc-task-panel__section ' +
  'tc-task-panel__section--'),
  'section kind class missing');
assert(page.includes('class="tc-task-panel__title" title="'),
  'section title is not a titled heading');
assert(page.includes('<span title="' +
  "'+esc(scTitle(kind,n))+'\" " +
  'class="tc-task-panel__count" aria-hidden="true">'),
  'section count missing, untitled or not aria-hidden');
assert(page.includes('<div class="tc-task-panel__list" title="' +
  "'+esc(tplTitle(title,kind,n))+'\">"),
  'section list missing');
assert(page.includes(`'<span class="tc-task-panel__empty" title="'` +
  `+esc(tpeTitle('no tasks'))+'">no tasks</span>'`),
  'empty state lost');

// PAGE style wires the staged selectors, incl. orders edge/media
for (const sel of ['.tc-task-panel{display:flex;flex-direction:column',
                   '.tc-task-panel__section{display:flex',
                   '.tc-task-panel__section--orders{' +
                     'border-inline-start:3px solid var(--tc-order-accent)}',
                   '.tc-task-panel__head{display:flex',
                   '.tc-task-panel__title{margin:0;',
                   '.tc-task-panel__count{flex:0 0 auto;',
                   '.tc-task-panel__list{display:flex;flex-direction:column',
                   '.tc-task-panel__list>*{margin-bottom:0}',
                   '.tc-task-panel__empty{']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
for (const decl of ['font-variant-numeric:tabular-nums',
                    'border-radius:var(--tc-badge-radius)',
                    'overflow-wrap:anywhere',
                    '@media(max-width:560px)',
                    'prefers-reduced-motion:reduce',
                    'forced-colors:active']) {
  assert(page.includes(decl), 'PAGE CSS missing ' + decl);
}
// staged file still defines the same contract (no drift by copy)
for (const cls of ['tc-task-panel', 'tc-task-panel__section',
                   'tc-task-panel__section--orders',
                   'tc-task-panel__head', 'tc-task-panel__title',
                   'tc-task-panel__count', 'tc-task-panel__list',
                   'tc-task-panel__empty']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}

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

// behaviour identical: same endpoint, partition, row markup,
// escaping; panel is not a live region on its 3s refresh
assert(page.includes(`txt('/api/tasks?room='+encodeURIComponent(tasksRoom))`),
  'loadTasks endpoint changed');
assert(page.includes(`let ord=ps.filter(p=>p.a=='brainGAS'),` +
  `tsk=ps.filter(p=>p.a!='brainGAS');`),
  'order/task partition changed');
assert(page.includes('<article class="tc-order-card" aria-label="'),
  'order card row markup lost');
assert(page.includes(`esc(p.x)`) && page.includes(`esc(p.a)`),
  'task row escaping lost');
assert(!page.includes('id=tasks role=') &&
       !page.includes('id=tasks aria-live'),
  'tasks panel must not be a live region while it re-renders');

// ui-01/ui-02/design-08 wiring intact after this slice
assert(page.includes('<label>Name <input id=agent'),
  'agent input lost its visible label');
assert(page.includes("id=body aria-label='Message'"),
  'composer input lost accessible name');
assert(page.includes('<div class="tc-reply-bar tc-composer-reply" '),
  'composer-reply wiring lost');
assert(page.includes("<section class='card tc-room-list'"),
  'room-list wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-task-panel-ok');
