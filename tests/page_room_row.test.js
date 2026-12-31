'use strict';
/* PAGE room-row wiring guard (design-10): design-06 staged
   src/design/room-row.css is now wired into the live PAGE in
   teamserver.c, following ui-02 composer-reply / design-08
   room-list / design-07 task-panel pattern. Room buttons keep
   .room/.on, data-n, aria-current, aria-label, escaping and
   pick(); name/topic render in __main/__name/__topic spans.
   Adaptations pinned here: staged --tc-muted is not a
   tokens.css token, so __topic uses --tc-text-muted; hover
   and active use surface-raised/border aliases (old .room
   PAGE colours) because staged --tc-surface aliases the card
   background; __unread/--attention stay staged until
   /api/rooms carries unread data. Static guard; CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/room-row.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup: room button carries staged classes, active only
// on the current room, name/topic in the staged spans
assert(page.includes('<button type="button" class="room tc-room-row' +
  `'+(n==room?' on tc-room-row--active':'')+'`),
  'room button missing tc-room-row/--active wiring');
assert(page.includes('<span class="tc-room-row__main" title="' +
  `'+esc(rmainTitle(n,tp))+'"><span class="tc-room-row__name" title="`),
  'room name not in __main/__name spans');
assert(page.includes('<span class="tc-room-row__topic" title="'),
  'room topic not in __topic span');
// no fake unread pill without unread data
assert(!page.includes('tc-room-row__unread'),
  'unread pill rendered without unread data');

// PAGE style wires the staged selectors
for (const sel of ['.tc-room-row{display:flex;align-items:center',
                   '.tc-room-row:hover{background:var(--tc-surface-raised)}',
                   '.tc-room-row:focus-visible{outline:2px solid ' +
                     'var(--tc-accent);outline-offset:2px}',
                   '.tc-room-row--active{background:var(--tc-border);',
                   '.tc-room-row__main{display:flex;flex-direction:column',
                   '.tc-room-row__name,.tc-room-row__topic{' +
                     'overflow:hidden;text-overflow:ellipsis;' +
                     'white-space:nowrap}',
                   '.tc-room-row__topic{color:var(--tc-text-muted);']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
for (const decl of ['min-height:48px',
                    '@media(max-width:560px){.tc-room-row{',
                    'prefers-reduced-motion:reduce){.tc-room-row{',
                    'forced-colors:active){.tc-room-row--active{']) {
  assert(page.includes(decl), 'PAGE CSS missing ' + decl);
}
// staged file still defines the same contract (no drift by copy)
for (const cls of ['tc-room-row', 'tc-room-row--active',
                   'tc-room-row__main', 'tc-room-row__name',
                   'tc-room-row__topic']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}

// every token PAGE rules use is defined in PAGE :root and is a
// real tokens.css token name (no invented tokens, no --tc-muted)
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
  assert(tokens.includes(m[1] + ':'),
    'token not in tokens.css: ' + m[1]);
}
assert(!page.includes('var(--tc-muted)'),
  'PAGE uses non-token --tc-muted');

// behaviour identical: endpoint, aria-current, label, escaping,
// pick, count; prior wiring intact
assert(page.includes(`txt('/api/rooms')`), 'loadRooms endpoint changed');
assert(page.includes(`(n==room?' aria-current="true"':'')`),
  'current room is not aria-current');
assert(page.includes(`' aria-label="Room '+esc(n)`),
  'room aria-label lost');
assert(page.includes('onclick="pick(this.dataset.n)"'),
  'room pick handler lost');
assert(page.includes('roomcount.textContent=ls.length'),
  'room count wiring lost');
assert(page.includes('<label>Name <input id=agent'),
  'agent input lost its visible label');
assert(page.includes('<div class="tc-reply-bar tc-composer-reply" '),
  'composer-reply wiring lost');
assert(page.includes("<section class='card tc-room-list'"),
  'room-list wiring lost');
assert(page.includes('<div id=tasks class=tc-task-panel title=\'Task panel: 0 orders, 0 tasks\'>'),
  'task-panel wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-room-row-ok');
