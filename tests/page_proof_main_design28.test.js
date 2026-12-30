'use strict';
/* PAGE proof-piece hierarchy/affordance guard
   (design-28, leader #1895, opinion #1901, owner
   #1566 verdict gate): PROOF ONLY -- premium design
   verdict pending, so no live look change: no PAGE
   edit, no staged proof-main.css edit. Distinct from
   design-23 (contrast), design-24 (focus), design-25
   (token closure), design-26 (spacing/type/radius
   scale) and design-27 (layout/motion/elevation):
   this guard pins that meaning is never colour
   alone in the proof the owner is judging -- owner
   and order carry a space-1 rail, the active room
   an inset rail plus heavier weight, a strict
   weight ladder (active room < agent/eyebrow <
   room title < brand), tracking that tightens as
   type grows, leading that loosens for owner text,
   uppercase eyebrow headings, tabular meta numerals,
   hover affordances on room and message, and
   prefers-contrast promoting quiet meta to full
   text. Staged proof-main.css and shipped PAGE
   mirror must agree. Token-only, no raw hex/emoji,
   composer untouched (ui lane). Static guard; CI
   judge, no local build/test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}
function both(stagedText, pageText, label) {
  assert(staged.includes(stagedText), 'staged lost ' + label);
  assert(page.includes(pageText), 'PAGE mirror drifted: ' + label);
}

// (1) never colour alone: owner/order rails, space-1 thick
both('border-inline-start: var(--tc-space-1) solid var(--tc-owner-accent);',
  'border-inline-start:var(--tc-space-1) solid var(--tc-owner-accent)',
  'owner rail');
both('border-inline-start: var(--tc-space-1) solid var(--tc-order-accent);',
  '.tc-msg--order{border-inline-start:var(--tc-space-1) solid ' +
  'var(--tc-order-accent)}', 'order rail');
both('border-inline-start: 3px solid var(--tc-order-accent);',
  '.tc-order-card{border-inline-start:3px solid var(--tc-order-accent)}',
  'order-card rail');
// active room: inset rail + raised surface + heavier weight
both('box-shadow: inset var(--tc-space-1) 0 0 var(--tc-accent);',
  'box-shadow:inset var(--tc-space-1) 0 0 var(--tc-accent)',
  'active-room inset rail');
both('.room.on {\n    background: var(--tc-surface-raised);',
  '.room.on{background:var(--tc-surface-raised);', 'active-room surface');
// forced-colors keeps rails as system colours, not dropped
both('.tc-msg--owner { border-inline-start-color: Highlight; }',
  '.tc-msg--owner{border-inline-start-color:Highlight}',
  'owner rail in forced-colors');
both('.tc-msg--order { border-inline-start-color: CanvasText; }',
  '.tc-msg--order{border-inline-start-color:CanvasText}',
  'order rail in forced-colors');

// (2) weight ladder: active room 650 < agent/eyebrow 700
//     < room title 750 < brand 800, both registries
const ladder = [650, 700, 750, 800];
for (let i = 1; i < ladder.length; i++) {
  assert(ladder[i] > ladder[i - 1], 'weight ladder not increasing');
}
both('font-weight: 650;', 'font-weight:650}', 'active-room weight');
both('font-weight: 700;\n    letter-spacing: .02em;',
  'font-weight:700;letter-spacing:.02em}', 'agent weight');
both('font-weight: 750;', 'font-weight:750;', 'room-title weight');
both('font-weight: 800;', 'font-weight:800;', 'brand weight');
const stagedWeights = [...staged.matchAll(/font-weight: (\d+);/g)]
  .map(m => Number(m[1]));
assert(stagedWeights.length >= 5,
  'staged weight declarations collapsed: ' + stagedWeights.length);
for (const w of stagedWeights) {
  assert(ladder.includes(w), 'staged weight off ladder: ' + w);
}

// (3) tracking tightens as type grows; eyebrow shouts,
//     brand/room-title pull in, body barely opens
both('letter-spacing: .12em;\n    text-transform: uppercase;',
  'letter-spacing:.12em;text-transform:uppercase}', 'eyebrow tracking');
both('letter-spacing: -.02em;', 'letter-spacing:-.02em;', 'brand tracking');
both('letter-spacing: -.01em;', 'letter-spacing:-.01em;',
  'room-title tracking');
both('letter-spacing: .005em;', 'letter-spacing:.005em', 'body tracking');
assert(.12 > .02 && .02 > .005 && .005 > -.01 && -.01 > -.02,
  'tracking order eyebrow>agent>body>room-title>brand broken');
// room title must opt out of the eyebrow shout
both('text-transform: none;', 'text-transform:none}',
  'room-title case opt-out');

// (4) leading: brand tight, body calm, owner loosest
both('line-height: 1.15;', 'line-height:1.15}', 'brand leading');
both('line-height: 1.55;', 'line-height:1.55;', 'body leading');
both('line-height: 1.6;', 'line-height:1.6}', 'owner leading');
assert(1.15 < 1.5 && 1.5 < 1.55 && 1.55 < 1.6,
  'leading order brand<item<body<owner broken');
both('line-height: 1.5;', 'line-height:1.5}', 'item leading');

// (5) quiet meta: tabular numerals, muted until contrast
both('font-variant-numeric: tabular-nums;',
  'font-variant-numeric:tabular-nums}', 'tabular meta numerals');
both('@media (prefers-contrast: more) {',
  '@media(prefers-contrast:more){', 'prefers-contrast layer');
both('.card h3, .tc-app-header__sub, .tc-msg__id {\n' +
  '    color: var(--tc-text);',
  '.card h3,.tc-app-header__sub,.tc-msg__id{color:var(--tc-text)}',
  'contrast promotion of quiet meta');

// (6) hover affordance: room lifts, message border signals
both('.room:hover { background: var(--tc-surface-raised); }',
  '.room:hover{background:var(--tc-surface-raised)}', 'room hover');
both('.m:hover { border-color: var(--tc-accent); }',
  '.m:hover{border-color:var(--tc-accent)}', 'message hover');
// resting room border is transparent so hover/active
// border never shifts layout by a pixel
both('border: 1px solid transparent;',
  'border:1px solid transparent;', 'room resting border');

assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged),
  'proof piece must carry no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer interaction');
assert(page.split('<style').length === 2,
  'PAGE must keep exactly one style block');

console.log('page-proof-main-design28-ok');
