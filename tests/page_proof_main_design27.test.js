'use strict';
/* PAGE proof-piece layout/motion/elevation guard
   (design-27, leader #1863, opinion #1873, owner
   #1566 verdict gate): PROOF ONLY -- premium design
   verdict pending, so no live look change: no PAGE
   edit, no staged proof-main.css edit. Distinct from
   design-23 (contrast), design-24 (focus), design-25
   (token closure) and design-26 (spacing/type/radius
   scale): this guard pins the geometry and movement
   the owner is judging -- layout tokens agree between
   tokens.css and shipped PAGE :root, the 1440px cap
   leaves a real centre column beside sidebar + rail,
   engineer messages keep a 72ch measure while owner
   messages go full width, the 900px step-down is a
   single column, motion is colour-only on the badge
   token and zeroed under reduced-motion, and card
   elevation is one shadow token, removed under
   forced-colors. Token-only, no raw hex/emoji,
   composer untouched (ui lane). Static guard; CI
   judge, no local build/test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
const flat = s => s.replace(/\s+/g, '');
function token(text, name, where) {
  const m = text.match(new RegExp(name + ':\\s*([^;}]+)'));
  assert(m, where + ' missing token ' + name);
  return flat(m[1]);
}
function agreed(name, expected) {
  assert.strictEqual(token(tokens, name, 'tokens.css'), expected,
    name + ' changed in tokens.css');
  assert.strictEqual(token(root[1], name, 'PAGE :root'), expected,
    name + ' drifted in PAGE :root');
}

// (1) layout tokens: both registries, exact table
agreed('--tc-sidebar-w', '260px');
agreed('--tc-drawer-w', 'min(88vw,320px)');
agreed('--tc-header-h', '56px');
agreed('--tc-row-min', '48px');
agreed('--tc-agent-row-h', '48px');
agreed('--tc-tap-min', '44px');
assert(260 < 320, 'sidebar must stay narrower than drawer cap');
assert(100 - 88 >= 10, 'drawer must leave a visible scrim strip');
assert(56 > 48 && 48 > 44, 'header > row > tap target hierarchy');

// (2) desktop geometry: 1440 cap, sidebar + rail + centre
assert(staged.includes(
  'grid-template-columns: var(--tc-sidebar-w) minmax(0, 1fr) 300px;'),
  'staged main grid lost sidebar/centre/rail columns');
assert(staged.includes('max-width: 1440px;'),
  'staged main lost the 1440px cap');
assert(page.includes('main{grid-template-columns:var(--tc-sidebar-w) ' +
  'minmax(0,1fr) 300px;gap:var(--tc-space-4);' +
  'padding:var(--tc-space-4) var(--tc-space-6) var(--tc-space-6);' +
  'max-width:1440px}'), 'PAGE main grid mirror drifted');
// centre = cap - sidebar - rail - 2 gaps (space-4=16)
//          - 2 inline paddings (space-6=24)
const centre = 1440 - 260 - 300 - 2 * 16 - 2 * 24;
assert.strictEqual(centre, 800, 'centre column arithmetic changed');
assert(centre > 260 && centre > 300,
  'centre column must dominate sidebar and rail');
assert(staged.includes('position: sticky;') &&
  staged.includes('top: 0;') && staged.includes('z-index: 5;'),
  'staged header must stay sticky above the columns');
assert(page.includes('header{position:sticky;top:0;z-index:5;'),
  'PAGE sticky header mirror drifted');

// (3) reading measure: engineer 72ch, owner full width
assert(staged.includes('max-width: min(72ch, 94%);'),
  'engineer message measure must stay 72ch');
assert(page.includes('.m{max-width:min(72ch,94%);'),
  'PAGE engineer measure mirror drifted');
assert(staged.includes('.tc-msg--owner {\n    align-self: stretch;\n' +
  '    max-width: 100%;'), 'owner message must stretch full width');
assert(page.includes('.tc-msg--owner{align-self:stretch;max-width:100%;'),
  'PAGE owner stretch mirror drifted');

// (4) 900px step-down: one column, full-width messages
assert(staged.includes('@media screen and (max-width: 900px)'),
  'staged 900px breakpoint missing');
assert(staged.includes('grid-template-columns: minmax(0, 1fr);'),
  'mobile main must collapse to a single column');
assert(staged.includes('.m { max-width: 100%; padding: var(--tc-space-3); }'),
  'mobile messages must go full width');
assert(page.includes('@media screen and (max-width:900px){' +
  'header{padding:var(--tc-space-3) var(--tc-space-4)}' +
  'main{grid-template-columns:minmax(0,1fr);'),
  'PAGE 900px step-down mirror drifted');
assert(900 > 260 + 300, 'breakpoint must clear sidebar + rail');

// (5) motion: colour-only, badge token, zeroed on reduce
agreed('--tc-motion-badge', '160ms');
agreed('--tc-motion-pulse', '1.6s');
const transitions = [...staged.matchAll(/transition:\s*([^;]+);/g)]
  .map(m => flat(m[1]));
assert(transitions.length >= 3,
  'staged transitions collapsed: ' + transitions.length);
for (const t of transitions) {
  if (t === 'none') continue;
  for (const part of t.split(',')) {
    assert(/^(background-color|border-color)var\(--tc-motion-badge\)$/
      .test(part), 'proof motion must be colour-only: ' + part);
  }
}
assert(tokens.includes('--tc-motion-badge: 0ms; --tc-motion-pulse: 0s;'),
  'tokens.css reduced-motion must zero both motion tokens');
assert(page.includes('@media(prefers-reduced-motion:reduce){:root{' +
  '--tc-motion-badge:0ms;--tc-motion-pulse:0s}}'),
  'PAGE reduced-motion token zeroing drifted');
assert(page.includes('@media(prefers-reduced-motion:reduce){' +
  '.room,.m{transition:none}}'),
  'PAGE proof reduced-motion mirror drifted');

// (6) elevation: one shadow token, gone in forced-colors
agreed('--tc-shadow-card', flat('0 12px 32px rgba(0,0,0,.28)'));
const shadows = staged.split('box-shadow: var(--tc-shadow-card);')
  .length - 1;
assert.strictEqual(shadows, 3,
  'shadow-card must elevate header, card, owner only: ' + shadows);
assert(page.split('box-shadow:var(--tc-shadow-card)').length - 1 >= 3,
  'PAGE shadow-card mirror collapsed');
assert(staged.includes('@media (forced-colors: active)'),
  'staged forced-colors layer missing');
assert(page.includes('@media(forced-colors:active){header,.card,.m,' +
  '.item,.tc-order-card{border-color:CanvasText;box-shadow:none}'),
  'PAGE forced-colors must drop proof elevation');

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

console.log('page-proof-main-design27-ok');
