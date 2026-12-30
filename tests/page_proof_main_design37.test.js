'use strict';
/* PAGE proof-piece declaration-property guard
   (design-37, leader #2232, opinion #2235,
   owner #1566 verdict gate): PROOF ONLY --
   premium design verdict pending, so no live
   look change: no PAGE edit, no staged
   proof-main.css edit. Distinct from design-36
   (conditional-layer inventory) and design-35
   (focus/hover affordances): this guard pins
   the whole declaration vocabulary the owner
   is judging -- exactly 32 properties across
   104 declarations, all paint/layout/type, so
   no effect or behaviour property (filter,
   transform, animation, content, opacity,
   pointer-events, user-select, overflow,
   display, visibility, cursor) can enter the
   proof unreviewed and change what the owner
   sees or how the page behaves. The proof
   defines no custom properties of its own
   (tokens stay in the registry), carries no
   !important, no url() asset and no var()
   fallback that could fork a token value.
   Token-only, no raw hex/emoji, composer
   untouched (ui lane). Static guard; CI judge,
   no local build/test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');
const rules = [...bare.matchAll(/([^{}]+)\{([^{}]*)\}/g)]
  .map(([, sel, body]) => [sel.trim(), body.trim()])
  .filter(([sel]) => !sel.startsWith('@media'));
const props = [];
for (const [, body] of rules) {
  for (const decl of body.split(';').filter(Boolean)) {
    props.push(decl.slice(0, decl.indexOf(':')).trim());
  }
}

// (1) exact property inventory: 32 properties,
//     104 declarations, paint/layout/type only.
assert(props.length === 104,
  'proof declaration count drifted: ' + props.length);
assert(JSON.stringify([...new Set(props)].sort()) ===
  JSON.stringify([
    'align-self', 'background', 'border',
    'border-bottom', 'border-color',
    'border-inline-start',
    'border-inline-start-color', 'border-radius',
    'box-shadow', 'color', 'font-family',
    'font-size', 'font-variant-numeric',
    'font-weight', 'gap', 'grid-template-columns',
    'letter-spacing', 'line-height', 'margin',
    'margin-top', 'max-width', 'min-height',
    'outline', 'outline-color', 'outline-offset',
    'padding', 'position', 'scroll-padding-block',
    'text-transform', 'top', 'transition',
    'z-index']),
  'proof property inventory drifted: ' +
    [...new Set(props)].sort().join(','));

// (2) no effect/behaviour property can smuggle
//     a new visual or interaction mode into the
//     proof the owner is judging.
for (const banned of ['filter', 'backdrop-filter',
    'transform', 'animation', 'content', 'opacity',
    'pointer-events', 'user-select', 'overflow',
    'display', 'visibility', 'cursor', 'clip-path',
    'mask', 'mix-blend-mode', 'object-fit',
    'aspect-ratio', 'resize', 'appearance']) {
  assert(!props.includes(banned),
    'proof must not declare ' + banned);
}

// (3) no escape hatches: the proof defines no
//     custom property (token registry owns them),
//     forces nothing with !important, loads no
//     url() asset, and forks no token via a
//     var() fallback value.
assert(!/--[\w-]+\s*:/.test(bare),
  'proof must define no custom properties');
assert(!bare.includes('!important'),
  'proof must carry no !important');
assert(!bare.includes('url('),
  'proof must load no url() asset');
assert(!/var\([^)]*,/.test(bare),
  'proof var() must carry no fallback fork');

// (4) the only positioning in the proof is the
//     sticky header anchor: one position, one
//     top, one z-index, all on header -- no
//     absolute/fixed overlay can cover content.
const positioned = rules.filter(([, body]) =>
  /(^|;)\s*(position|top|z-index)\s*:/.test(body));
assert(JSON.stringify(positioned.map(([sel]) => sel)) ===
  JSON.stringify(['header']),
  'only header may position in the proof: ' +
    positioned.map(([sel]) => sel).join(','));
assert(!/position\s*:\s*(absolute|fixed)/.test(bare),
  'proof must carry no absolute/fixed overlay');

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

console.log('page-proof-main-design37-ok');
