'use strict';
/* PAGE forced-colors / focus-visible guard (design-03, leader
   #1139, opinion #1147): accessibility.css staged a global
   :focus-visible ring and forced-colors behaviour, but PAGE
   wired only per-component rings (skip-link slice left the
   global rule staged) and the raw PAGE base surfaces
   (body/header/.card/.room/.m/input/button.send/.item) had
   no forced-colors mapping at all, so Windows High Contrast
   users got author colours forced unpredictably and any
   focusable without a component class had no token ring.
   This slice wires the global ring (token only) plus a
   system-colour base layer. Component rules keep winning
   on specificity (.tc-*:focus-visible beats :focus-visible).
   No markup, behaviour or polling change; tc-sr-only and
   tc-tap-target stay staged. Static guard; CI is judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/accessibility.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract still exists and is token-only
assert(staged.includes(':focus-visible {'), 'staged global focus rule gone');
assert(staged.includes('outline: 2px solid var(--tc-focus-ring);'),
  'staged focus ring must stay on the focus token');
assert(staged.includes('@media (forced-colors: active)'),
  'staged forced-colors block gone');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged accessibility.css must stay token-only, no raw hex');

// PAGE wires the exact global ring + system-colour base layer
for (const sel of [
  ':focus-visible{outline:2px solid var(--tc-focus-ring);outline-offset:2px}',
  '@media(forced-colors:active){:focus-visible{outline-color:Highlight}',
  'body,header,.card{background:Canvas;color:CanvasText}',
  'header,.card{border-color:CanvasText}',
  '.room{background:Canvas;color:CanvasText}',
  '.room.on{outline:2px solid Highlight;outline-offset:-2px}',
  'input{background:Field;border-color:ButtonText;color:FieldText}',
  'button.send{background:ButtonFace;border:1px solid ButtonText;color:ButtonText}',
  '.m,.item,.tc-order-card{background:Canvas;border-color:CanvasText;color:CanvasText}',
  '.m.me{border-color:CanvasText}',
  '.m.ord{border-inline-start:6px solid Highlight}',
  'a{color:LinkText}}'
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// the wired block itself carries no raw hex (system colours only)
assert(page.includes('/* design-03: global'), 'design-03 block missing');
// start at the CSS itself: the comment cites leader #1139 /
// opinion #1147, which a naive hex regex would false-match
// leading quote anchors the bare global rule, not the
// earlier .tc-*:focus-visible component rules
const block = page.slice(page.indexOf('":focus-visible{outline:2px'));
assert(block.length > 0, 'design-03 CSS missing');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(block.slice(0, block.indexOf('</style>'))),
  'design-03 PAGE block must not add raw hex');

// focus token is real and defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
assert(tokens.includes('--tc-focus-ring:'), 'focus token not in tokens.css');
assert(root[1].includes('--tc-focus-ring:'), 'focus token not in PAGE :root');

// rest of accessibility.css stays staged, log not a live region
for (const cls of ['tc-sr-only', 'tc-tap-target']) {
  assert(!page.includes('.' + cls + '{') &&
         !page.includes('class=' + cls) &&
         !page.includes('class="' + cls),
    cls + ' wired outside its own slice');
}
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-forced-colors-ok');
