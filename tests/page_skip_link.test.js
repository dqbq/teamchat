'use strict';
/* PAGE skip-link wiring guard (ui-02): design-09 staged
   src/design/accessibility.css .tc-skip-link is now wired
   into the live PAGE in teamserver.c, following the prior
   staged-slice pattern (reuse PAGE :root --tc-* aliases, no
   new colour values). First focusable element, off-screen
   until :focus-visible, jumps keyboard users past the header
   and room list to the message input. Adaptations pinned
   here: target is #body (aria-labelled composer input, the
   primary task) not an invented landmark id; tc-sr-only /
   tc-tap-target and the global :focus-visible rule stay
   staged, components keep their own focus rings.
   Static guard only; CI is the judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/accessibility.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup: skip link is the first element after </style>,
// before the header, targeting the real composer input
assert(page.includes('</style><a class=tc-skip-link href=#body>' +
  'Skip to message input</a>' +
  "<header title='App header: teamchat - " +
  "agent team contribution system'>"),
  'skip link markup missing or not first');
assert(page.includes("id=body aria-label='Message'"),
  'skip link target #body lost its accessible name');
// rest of accessibility.css stays staged, not half-wired
// (selector/markup forms only: the PAGE comment names them)
for (const cls of ['tc-sr-only', 'tc-tap-target']) {
  assert(!page.includes('.' + cls + '{') &&
         !page.includes('class=' + cls) &&
         !page.includes('class="' + cls),
    cls + ' wired outside its own slice');
}

// PAGE style wires the staged selector: hidden until focus
for (const sel of ['.tc-skip-link{position:absolute;' +
                     'left:var(--tc-space-2);top:-100px;z-index:10;',
                   'background:var(--tc-surface-raised);' +
                     'color:var(--tc-text);' +
                     'border:1px solid var(--tc-border);' +
                     'border-radius:var(--tc-radius-sm);',
                   '.tc-skip-link:focus-visible{top:var(--tc-space-2);' +
                     'outline:2px solid var(--tc-focus-ring);' +
                     'outline-offset:2px}',
                   'forced-colors:active){.tc-skip-link{']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// staged file still defines the same contract (no drift by copy)
assert(staged.includes('.tc-skip-link'), 'staged css missing .tc-skip-link');
assert(staged.includes('.tc-skip-link:focus-visible'),
  'staged css missing skip-link focus rule');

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

// behaviour identical: prior wiring intact, log not a live region
assert(page.includes(`txt('/api/messages?room='`),
  'load endpoint changed');
assert(page.includes('<div class=tc-room-header>'),
  'room-header wiring lost');
assert(page.includes('class="room tc-room-row'),
  'room-row wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-skip-link-ok');
