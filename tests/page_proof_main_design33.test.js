'use strict';
/* PAGE proof-piece flat-surface guard (design-33,
   leader #2089, opinion #2092, owner #1566 verdict
   gate): PROOF ONLY -- premium design verdict
   pending, so no live look change: no PAGE edit,
   no staged proof-main.css edit. Distinct from
   design-23 (contrast), design-24 (focus),
   design-25 (token closure), design-26 (scale),
   design-27 (layout/motion/elevation), design-28
   (hierarchy/affordance), design-29 (cascade/
   scope), design-30 (reflow/direction), design-31
   (paint-only state/stacking) and design-32
   (colour role): this guard pins that the proof
   the owner is judging stays flat and self-
   contained. Depth comes only from the card
   shadow token, hairlines and radius tokens --
   no blur or glass, no image or texture, no glow,
   no mask or blend trick, and nothing fetched
   from outside: no url(), @import, @font-face,
   @supports or vendor prefix can smuggle a look
   past the token registry or make the premium
   piece depend on an asset. Backgrounds are flat
   surface tokens only. Token-only, no raw
   hex/emoji, composer untouched (ui lane). Static
   guard; CI judge, no local build/test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');

// Every innermost declaration block, so media-query
// preludes (max-width) are never read as declarations.
const decls = [];
for (const block of bare.matchAll(/\{([^{}]*)\}/g)) {
  for (const part of block[1].split(';')) {
    const at = part.indexOf(':');
    if (at > 0) decls.push([part.slice(0, at).trim(),
      part.slice(at + 1).trim()]);
  }
}
assert(decls.length >= 80,
  'proof declarations collapsed: ' + decls.length);

// (1) no effects layer: the proof may not blur,
//     glow, texture, mask, blend or hint its way
//     to a premium look the tokens never approved.
const EFFECTS = ['filter', 'backdrop-filter',
  'background-image', 'background-attachment',
  'background-blend-mode', 'mix-blend-mode',
  'text-shadow', 'clip-path', 'mask', 'mask-image',
  'will-change', 'perspective', 'rotate', 'scale',
  'translate', 'isolation'];
for (const [prop] of decls) {
  assert(!EFFECTS.includes(prop),
    'proof must stay flat, no ' + prop);
  assert(!/^-(webkit|moz|ms|o)-/.test(prop),
    'proof must carry no vendor prefix: ' + prop);
}
assert(!/url\s*\(|@import|@font-face|@supports/.test(bare),
  'proof must fetch nothing and gate on nothing');

// (2) backgrounds are flat surface tokens only:
//     exactly the seven surfaces the owner sees,
//     never an image, gradient or raw colour.
const backgrounds = decls.filter(([prop]) =>
  prop === 'background').map(([, value]) => value);
assert(backgrounds.length === 7,
  'proof background count drifted: ' + backgrounds.length);
for (const value of backgrounds) {
  assert(/^var\(--tc-(bg|surface|surface-raised)\)$/.test(value),
    'background must be a flat surface token: ' + value);
}

// (3) depth is one shadow vocabulary: the card
//     token on header/card/owner, the inset accent
//     rail on the active room, and none handed to
//     forced-colors. Radius likewise: lg on cards
//     and messages, md on rooms and items.
const shadows = decls.filter(([prop]) =>
  prop === 'box-shadow').map(([, value]) => value);
const count = (list, want) =>
  list.filter(value => value === want).length;
assert(shadows.length === 6,
  'proof shadow count drifted: ' + shadows.length);
assert(count(shadows, 'var(--tc-shadow-card)') === 3,
  'card shadow must sit on header, card and owner');
assert(count(shadows,
  'inset var(--tc-space-1) 0 0 var(--tc-accent)') === 1,
  'inset shadow is only the active-room rail');
assert(count(shadows, 'none') === 2,
  'shadow none belongs to forced-colors alone');
const radii = decls.filter(([prop]) =>
  prop === 'border-radius').map(([, value]) => value);
assert(radii.length === 4,
  'proof radius count drifted: ' + radii.length);
assert(count(radii, 'var(--tc-radius-lg)') === 2,
  'large radius is card and message only');
assert(count(radii, 'var(--tc-radius-md)') === 2,
  'medium radius is room and item only');

// (4) shipped PAGE mirrors the flat surfaces once:
//     sticky header and card on the shadow token,
//     active room on its inset rail.
for (const mirror of [
  'header{position:sticky;top:0;z-index:5;' +
    'padding:var(--tc-space-3) var(--tc-space-6);' +
    'background:var(--tc-surface);' +
    'border-bottom:1px solid var(--tc-border);' +
    'box-shadow:var(--tc-shadow-card)}',
  '.card{background:var(--tc-surface);' +
    'border:1px solid var(--tc-border);' +
    'border-radius:var(--tc-radius-lg);',
  '.room.on{background:var(--tc-surface-raised);' +
    'border-color:var(--tc-border);' +
    'box-shadow:inset var(--tc-space-1) 0 0 ' +
    'var(--tc-accent);']) {
  assert(page.split(mirror).length === 2,
    'PAGE must mirror flat surface once: ' + mirror);
}

assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged),
  'proof piece must carry no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer interaction');
assert(page.split('<style').length === 2,
  'PAGE must keep exactly one style block');

console.log('page-proof-main-design33-ok');
