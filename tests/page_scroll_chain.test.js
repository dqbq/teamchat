'use strict';
/* PAGE scroll-chaining wiring guard (ui-04):
   src/design/scroll-chain.css wired into PAGE. The
   message log is the main scroll region but was the one
   region without overscroll containment (the room list
   already contains its overscroll), so hitting either
   end of the log chained the gesture to the whole page
   and touch overscroll could pull-to-refresh mid-read.
   Now the log contains its overscroll, keyword only;
   page-level scrolling and refresh stay untouched. No
   markup, behaviour or polling change; module carries
   no animation. Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/scroll-chain.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, keyword-only, no animation, no emoji
for (const sel of ['.tc-scroll-region--log {',
                   'overscroll-behavior: contain;']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged scroll-chain.css must stay keyword-only, no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'scroll-chain module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'scroll-chain module must carry no emoji');
// containment is scoped to the log, never the page at large
assert(!/^\s*(html|body|:root)\s*\{[^}]*overscroll/m.test(staged),
  'overscroll containment must not swallow page scrolling');

// PAGE wires the exact rule on the log, once, inside the
// style block, after the native-controls layer
const rule = '#log{overscroll-behavior:contain}';
assert(page.includes(rule), 'PAGE CSS missing ' + rule);
assert(page.split(rule).length === 2, 'PAGE CSS duplicated ' + rule);
assert(page.indexOf(rule) >
       page.indexOf(':root{color-scheme:dark;'),
  'scroll-chain rule must follow the native-controls layer');
assert(page.indexOf(rule) < page.indexOf('</style>'),
  'scroll-chain rule must stay inside the style block');
// room list keeps its own containment, exactly as before
assert(page.includes('overscroll-behavior:contain;scrollbar-gutter:stable'),
  'room-list overscroll containment lost');
// no page-level overscroll rule snuck in with this slice
assert(!page.includes('html{overscroll') &&
       !page.includes('body{overscroll'),
  'page-level overscroll rule wired outside its own slice');

// markup untouched: log mount and skip link stay pinned
assert(page.includes('<div id=log>'), 'pinned #log markup lost');
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');

console.log('page-scroll-chain-ok');
