'use strict';
/* PAGE viewport wiring guard (design-15, opinion 1335):
   src/design/viewport.css wired into PAGE. The log was
   sized 58vh (46vh under 900px); on phones vh counts
   the area behind the collapsing URL bar, so the log
   overshot the visible screen and jumped as browser
   chrome showed/hid. Screen-only dvh heights now track
   the visible viewport, vh stays as fallback, print
   layer untouched. No markup, behaviour or polling
   change; module carries no animation. Static guard;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/viewport.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, screen-scoped, no animation, no emoji
for (const sel of ['@media screen {',
                   'height: 58dvh;',
                   '@media screen and (max-width: 900px) {',
                   'height: 46dvh;']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged viewport.css must carry no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'viewport module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'viewport module must carry no emoji');
// screen scope only: print sizing must never come from here
assert(!staged.includes('@media print'),
  'viewport module must stay screen-only');

// PAGE wires the exact rules, once each
for (const sel of [
  '@media screen{#log{height:58dvh}}',
  '@media screen and (max-width:900px){#log{height:46dvh}}'
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
  assert(page.split(sel).length === 2, 'PAGE CSS duplicated ' + sel);
}
// vh fallback rules stay for browsers without dvh
assert(page.includes('#log{height:58vh;overflow:auto'),
  '58vh fallback rule lost');
assert(page.includes('@media(max-width:900px){main{grid-template-columns:1fr}#log{height:46vh}}'),
  '46vh fallback rule lost');
// dvh rules come after the vh fallbacks so they win the cascade
assert(page.indexOf('@media screen{#log{height:58dvh}}') >
       page.indexOf('#log{height:58vh;overflow:auto'),
  '58dvh must follow the 58vh fallback');
assert(page.indexOf('@media screen and (max-width:900px){#log{height:46dvh}}') >
       page.lastIndexOf('#log{height:46vh}'),
  '46dvh must follow the 46vh fallback');
// wired after the touch layer, still inside <style>
assert(page.indexOf('@media screen{#log{height:58dvh}}') >
       page.indexOf('button,a,input{touch-action:manipulation}'),
  'viewport rules must follow the touch layer');
assert(page.indexOf('@media screen{#log{height:58dvh}}') <
       page.indexOf('</style>'),
  'viewport rules must stay inside the style block');
// print layer keeps its own expanded log height
assert(page.includes('#log{height:auto;overflow:visible;padding-right:0}'),
  'print log height rule lost');
// the wired block itself carries no raw hex
const block = page.slice(page.indexOf('@media screen{#log{height:58dvh}}'));
assert(!/#[0-9a-fA-F]{3,8}\b/.test(block.slice(0, block.indexOf('</style>'))),
  'design-15 PAGE block must not add raw hex');

// markup untouched: skip link, composer and identity inputs
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');
assert(page.includes('<input id=agent class=tc-app-header__input'),
  'pinned identity input markup lost');
assert(page.includes('<div id=log>'), 'pinned #log markup lost');

console.log('page-viewport-ok');
