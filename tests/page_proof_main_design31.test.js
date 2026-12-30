'use strict';
/* PAGE proof-piece paint-only state / stacking guard
   (design-31, leader #2004, owner #1566 verdict
   gate): PROOF ONLY -- premium design verdict
   pending, so no live look change: no PAGE edit,
   no staged proof-main.css edit. Distinct from
   design-23 (contrast), design-24 (focus),
   design-25 (token closure), design-26 (scale),
   design-27 (layout/motion/elevation), design-28
   (hierarchy/affordance), design-29 (cascade/
   scope) and design-30 (reflow/direction): this
   guard pins that interacting with the proof the
   owner is judging never moves it. State changes
   are paint-only -- the room reserves a 1px
   transparent border so becoming active recolours
   a border that already exists, room/message hover
   changes background/border colour only, and focus
   is an outline -- so nothing the owner hovers,
   focuses or selects reflows the column under
   them. Transitions animate colour properties
   only, never geometry, and are zeroed under
   reduced motion. Stacking is disciplined: the
   sticky header is the proof's only positioned
   element and its only z-index, so no card or
   message can paint over it or invent a layer;
   nothing is hidden, faded, made unselectable or
   click-transparent by the proof layer. Known
   limit, pinned not hidden: the active room also
   gains font-weight 650, which can widen its label
   -- removing that is a live visual change and
   waits for the owner verdict. Token-only, no raw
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

// (1) stacking: one positioned element, the sticky
//     header at top 0 with the only z-index; no
//     transform, animation or keyframes can lift
//     proof content into a new layer.
assert((bare.match(/\bposition\s*:/g) || []).length === 1,
  'proof must position exactly one element (the header)');
assert(/header\s*\{[^}]*position:\s*sticky;[^}]*top:\s*0;[^}]*z-index:\s*5;/
  .test(bare), 'sticky header must pin top 0 / z-index 5');
assert((bare.match(/\bz-index\s*:/g) || []).length === 1,
  'proof must carry exactly one z-index');
assert(!/(^|[;{]\s*)transform\s*:|@keyframes|\banimation\s*:/m.test(bare),
  'proof must not transform or animate content');
assert(page.split('header{position:sticky;top:0;z-index:5;').length === 2,
  'PAGE must mirror the sticky header once');

// (2) paint-only states: the room border is
//     reserved transparent up front, so active and
//     hover states recolour existing geometry;
//     message hover touches border colour only.
assert(bare.includes('border: 1px solid transparent'),
  'room must reserve its border before it is active');
for (const rule of [
  '.room:hover { background: var(--tc-surface-raised); }',
  '.m:hover { border-color: var(--tc-accent); }']) {
  assert(bare.includes(rule), 'hover must stay paint-only: ' + rule);
}
const active = bare.match(/\.room\.on\s*\{([^}]*)\}/);
assert(active, 'active room rule missing');
assert(!/\b(padding|margin|width|height|font-size|border-width)\s*:/
  .test(active[1]), 'active room must not change geometry');
// pinned limit: the one non-paint state change is
// the active-room weight; count it so a second
// geometry-affecting state cannot creep in.
assert((active[1].match(/font-weight:\s*650/g) || []).length === 1,
  'active-room weight stays the one pinned state limit');
for (const mirror of [
  '.room{min-height:var(--tc-tap-min);padding:var(--tc-space-3);' +
    'border:1px solid transparent;',
  '.room:hover{background:var(--tc-surface-raised)}',
  '.room.on{background:var(--tc-surface-raised);' +
    'border-color:var(--tc-border);',
  '.m:hover{border-color:var(--tc-accent)}']) {
  assert(page.split(mirror).length === 2,
    'PAGE must mirror paint-only state once: ' + mirror);
}

// (3) colour-only motion: every transition names
//     colour properties on the motion token (or
//     none under reduced motion), never geometry,
//     so state feedback cannot slide layout around.
const transitions = [...bare.matchAll(/transition:\s*([^;]+);/g)]
  .map(m => m[1].replace(/\s+/g, ' ').trim());
assert(transitions.length === 3,
  'proof transition rules collapsed: ' + transitions.length);
for (const value of transitions) {
  assert(!/\b(all|width|height|padding|margin|transform|top|left|font)\b/
    .test(value), 'transition must not animate geometry: ' + value);
  assert(value === 'none' ||
    /^(background-color|border-color) var\(--tc-motion-badge\)/.test(value),
    'transition must stay on colour + motion token: ' + value);
}

// (4) nothing hidden or inert: the proof layer
//     never fades, hides, unselects or click-blocks
//     the content the owner is judging.
assert(!/\b(opacity|visibility|pointer-events|user-select|cursor)\s*:/
  .test(bare), 'proof must not fade/hide/unselect/click-block content');
assert(!/\bdisplay\s*:/.test(bare),
  'proof must not restyle display (layout lane owns it)');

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

console.log('page-proof-main-design31-ok');
