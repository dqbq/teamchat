'use strict';
/* PAGE room-header wiring guard (ui-01): design-02 staged
   src/design/room-header.css is now wired into the live PAGE
   in teamserver.c, following ui-02 composer-reply / design-10
   room-row / design-01 agent-row / design-11 message-meta /
   design-09 task-row / design-04 message-actions pattern.
   Pivot named: ui-01 opinion #905 planned message-actions,
   design-04 landed that wiring first (48c30df), so this is
   design-09 #899 proposal (2) instead, no duplicate.
   Only the title surface is wired: #title keeps its id and
   pick() textContent behaviour, room name clips in CSS only.
   Adaptations pinned here: wrapper is a div inside the card,
   title margin/text-transform reset (.card h3 uppercase is
   for panel labels, a room name is an identifier), header-h
   and font-size-lg aliases at their tokens.css values, no new
   colours. __meta/__actions stay staged: no fake message
   count, no invented header actions. Static guard; CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/room-header.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup: header wrapper + title heading, id and room
// placeholder intact so pick() and __ROOM__ splice still work.
// #log no longer empty: design-05 (20b1f0c) intentionally wired
// the loading empty-state as its initial content, pinned by
// page_empty_state.test.js; header seam updated to match, not
// weakened -- the loading child is asserted here too.
assert(page.includes('<div class=tc-room-header>' +
  '<h3 id=title class=tc-room-header__title ' +
  "title='Current room: __ROOM__'>__ROOM__</h3></div>" +
  "<div id=log><div class='tc-empty-state " +
  "tc-empty-state--loading' data-state=loading aria-busy=true>"),
  'room header title markup missing');
// ui-07 composer-draft seam: pick() now saves/restores the
// per-room draft and clears reply before the title update;
// title behaviour itself is unchanged and still pinned.
assert(page.includes('function pick(n){if(n!=room){') &&
       page.includes('unseenNew=0}title.textContent=n;' +
                'title.title=rhTitle(n);'),
  'pick() title behaviour changed');
// meta/actions stay staged, not half-wired with fake data
for (const cls of ['tc-room-header__meta', 'tc-room-header__actions']) {
  assert(!page.includes(cls), cls + ' wired outside its own slice');
}

// PAGE style wires the staged selectors
for (const sel of ['.tc-room-header{display:flex;align-items:center;' +
                     'flex-wrap:wrap;gap:var(--tc-space-1) ' +
                     'var(--tc-space-3);min-height:var(--tc-header-h)',
                   'background:var(--tc-surface);' +
                     'border-bottom:1px solid var(--tc-border);' +
                     'color:var(--tc-text)',
                   '.tc-room-header__title{margin:0;flex:0 1 auto;' +
                     'min-width:0;overflow:hidden;white-space:nowrap;' +
                     'text-overflow:ellipsis;' +
                     'font-size:var(--tc-font-size-lg);font-weight:600;' +
                     'text-transform:none;letter-spacing:normal}']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
for (const decl of ['@media(max-width:560px){.tc-room-header{',
                    'forced-colors:active){.tc-room-header{']) {
  assert(page.includes(decl), 'PAGE CSS missing ' + decl);
}
// staged file still defines the same contract (no drift by copy)
for (const cls of ['tc-room-header', 'tc-room-header__title']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}

// every token PAGE rules use is defined in PAGE :root and is a
// real tokens.css token name (no invented tokens); the two new
// aliases carry their tokens.css values
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
  assert(tokens.includes(m[1] + ':'),
    'token not in tokens.css: ' + m[1]);
}
assert(root[1].includes('--tc-header-h:56px'),
  'header-h alias must match tokens.css value');
assert(root[1].includes('--tc-font-size-lg:16px'),
  'font-size-lg alias must match tokens.css value');

// behaviour identical: endpoints, prior wiring intact, log not
// a live region while it re-renders wholesale
assert(page.includes(`txt('/api/messages?room='`),
  'load endpoint changed');
assert(page.includes('<div class="tc-msg__actions">'),
  'message-actions wiring lost');
assert(page.includes('<header class="tc-msg__head" title="' + `'+esc(mhTitle(m.a,m.id))+'">`),
  'message-meta wiring lost');
assert(page.includes('class="room tc-room-row'),
  'room-row wiring lost');
assert(page.includes("<section class='card tc-room-list'"),
  'room-list wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-room-header-ok');
