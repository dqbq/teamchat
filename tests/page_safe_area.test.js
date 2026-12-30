'use strict';
/* PAGE safe-area wiring guard (design-13, opinion 1276):
   PAGE had no safe-area handling (design04-mobile drift
   item 6): viewport meta lacked viewport-fit=cover, so
   env(safe-area-inset-*) read zero on notched phones,
   and fixed header/main padding let a landscape notch
   or the home indicator crowd the header identity
   fields and the composer column. This slice opts into
   cover and makes screen header/main padding
   max(existing padding, inset), so zero-inset spacing
   is unchanged and print stays untouched. No markup
   beyond the viewport meta value, no behaviour or
   polling change, no animation. Static guard; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/safe-area.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, screen-scoped, no hex/emoji/animation
for (const sel of ['@media screen',
                   'padding-top: max(14px, env(safe-area-inset-top));',
                   'padding-left: max(20px, env(safe-area-inset-left));',
                   'padding-right: max(20px, env(safe-area-inset-right));',
                   'padding-left: max(14px, env(safe-area-inset-left));',
                   'padding-right: max(14px, env(safe-area-inset-right));',
                   'padding-bottom: max(14px, env(safe-area-inset-bottom));']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged safe-area.css must carry no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'safe-area module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'safe-area module must carry no emoji');
// every inset rule stays inside the screen block: print untouched
assert(staged.indexOf('@media screen') <
       staged.indexOf('env(safe-area-inset-top)'),
  'safe-area declarations must stay inside @media screen');

// PAGE opts into cover exactly once, in the viewport meta
const vp = "content='width=device-width,initial-scale=1,viewport-fit=cover'";
assert(page.includes(vp), 'viewport-fit=cover missing from PAGE meta');
// the PAGE wiring comment also names viewport-fit=cover in
// prose; pin the meta value itself, exactly once
assert(page.split(vp).length === 2,
  'viewport-fit=cover meta duplicated');

// PAGE wires the exact rules, once each
for (const sel of [
  '@media screen{header{padding-top:max(14px,env(safe-area-inset-top));' +
    'padding-left:max(20px,env(safe-area-inset-left));' +
    'padding-right:max(20px,env(safe-area-inset-right))}',
  'main{padding-left:max(14px,env(safe-area-inset-left));' +
    'padding-right:max(14px,env(safe-area-inset-right));' +
    'padding-bottom:max(14px,env(safe-area-inset-bottom))}}'
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
  assert(page.split(sel).length === 2, 'PAGE CSS duplicated ' + sel);
}
// wired after the print layer, inside <style>
assert(page.indexOf('@media screen{header{') >
       page.indexOf('@media print{'),
  'safe-area rules must follow the print layer');
assert(page.indexOf('@media screen{header{') < page.indexOf('</style>'),
  'safe-area rules must stay inside the style block');
// the wired block itself carries no raw hex
const block = page.slice(page.indexOf('@media screen{header{'));
assert(!/#[0-9a-fA-F]{3,8}\b/.test(block.slice(0, block.indexOf('</style>'))),
  'design-13 PAGE block must not add raw hex');

// zero-inset look untouched: base paddings and print reset intact
assert(page.includes('header{padding:14px 20px;'),
  'screen header base padding changed');
assert(page.includes('gap:14px;padding:14px;max-width:1280px'),
  'screen main base padding changed');
assert(page.includes('main{display:block;max-width:none;padding:0}'),
  'print main reset changed');
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');

console.log('page-safe-area-ok');
