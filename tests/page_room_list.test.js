'use strict';
/* PAGE room-list wiring guard (design-08): design-05 staged
   src/design/room-list.css is now wired into the live PAGE in
   teamserver.c, on the existing Rooms section (extra classes,
   same room buttons/behaviour). Pins real wiring (classes in
   markup + selectors in PAGE style + every token used defined
   in PAGE and known to tokens.css), ui-01 accessibility and
   ui-02 composer-reply wiring surviving, and golden markers.
   Static guard only; CI is judge. Colour tokens alias the PAGE
   palette until tokens.css itself loads; badge/spacing/radius/
   font values match tokens.css. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/room-list.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup carries the staged contract, h3 semantics kept,
// scroll region focusable and named as the staged file advised
assert(page.includes("<section class='card tc-room-list' tabindex=0 " +
  "aria-label='Rooms' title='Room list section: Rooms'>"),
  'rooms section missing tc-room-list wiring');
assert(page.includes("<div class=tc-room-list__head title='Room list header: Rooms'>" +
  "<h3 class=tc-room-list__title title='Room list title: Rooms'>Rooms</h3>" +
  '<span class=tc-room-list__count id=roomcount ' +
  "aria-label='Room count' title='0 rooms'>0</span></div>"),
  'room-list head/title/count markup missing');
assert(page.includes("<div id=rooms class=tc-room-list__items " +
  "title='Room list items: Rooms'>"),
  'rooms mount missing tc-room-list__items');

// PAGE style wires the staged selectors incl. focus/media
for (const sel of ['.tc-room-list{display:flex;flex-direction:column',
                   '.tc-room-list:focus-visible{outline:2px solid ' +
                     'var(--tc-accent)',
                   '.tc-room-list__head{display:flex',
                   '.tc-room-list__title{margin:0',
                   '.tc-room-list__count{flex:none',
                   '.tc-room-list__items{display:flex']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
for (const decl of ['overflow-y:auto',
                    'overscroll-behavior:contain',
                    'scrollbar-gutter:stable',
                    'text-overflow:ellipsis',
                    'border-radius:var(--tc-badge-radius)',
                    'font-variant-numeric:tabular-nums',
                    'list-style:none',
                    '@media(max-width:560px)',
                    'prefers-reduced-motion:reduce',
                    'forced-colors:active']) {
  assert(page.includes(decl), 'PAGE CSS missing ' + decl);
}
for (const cls of ['tc-room-list', 'tc-room-list__head',
                   'tc-room-list__title', 'tc-room-list__count',
                   'tc-room-list__items']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}

// every token PAGE uses is defined in PAGE :root and is a real
// tokens.css token name (no invented tokens, no drift by copy)
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
  assert(tokens.includes(m[1] + ':'),
    'token not in tokens.css: ' + m[1]);
}

// behaviour identical apart from the count: same room buttons,
// aria-current, escaping, pick; count mirrors the room lines
assert(page.includes('roomcount.textContent=ls.length;'),
  'room count not updated from room lines');
assert(page.includes('<button type="button" class="room'),
  'room button type missing');
assert(page.includes(`(n==room?' aria-current="true"':'')`),
  'current room is not aria-current');
assert(page.includes(`aria-label="Room '+esc(n)+(n==room?', current':'')`),
  'room button accessible name missing or unescaped');
assert(page.includes('onclick="pick(this.dataset.n)"'),
  'room pick behaviour changed');

// ui-01 accessibility + ui-02 composer-reply wiring intact
assert(page.includes('<label>Name <input id=agent'),
  'agent input lost its visible label');
assert(page.includes("id=body aria-label='Message'"),
  'composer input lost accessible name');
assert(page.includes('tc-composer-reply'),
  'composer-reply wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-room-list-ok');
