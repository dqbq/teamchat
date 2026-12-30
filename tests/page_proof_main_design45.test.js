'use strict';
/* PAGE proof-piece property layer-incidence guard
   (design-45, opinion posted upgrade-lab, owner
   #1566 verdict gate): PROOF ONLY -- premium
   design verdict pending, so no live look change:
   no PAGE edit, no staged proof-main.css edit.
   Distinct from design-44 (selector incidence),
   design-43 (token layer-spend, incl. the per-
   layer declaration census) and design-37 (total
   property vocabulary): this pins WHICH
   properties each @media layer may touch. The
   narrow layer reflows only -- padding, grid,
   gap, max-width, font-size, never paint.
   Contrast touches color alone, reduced-motion
   transition alone. Forced-colors repaints
   borders, outlines and shadows only, and is
   the sole layer debuting properties: the two
   -color longhands that repaint rails and the
   focus ring without moving geometry. Token-
   only, no raw hex/emoji, composer untouched
   (ui lane). Static guard; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// Split the staged piece into its top-level
// @media layers, brace-matched, in source order.
const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');
const layers = [];
for (const m of bare.matchAll(/@media([^{]+)\{/g)) {
  let depth = 1;
  let j = m.index + m[0].length;
  const start = j;
  while (depth > 0) {
    if (bare[j] === '{') depth += 1;
    else if (bare[j] === '}') depth -= 1;
    j += 1;
  }
  layers.push([m[1].trim().replace(/\s+/g, ' '),
    bare.slice(start, j - 1)]);
}
assert(JSON.stringify(layers.map(([name]) => name)) ===
  JSON.stringify(['screen',
    'screen and (max-width: 900px)',
    '(prefers-contrast: more)',
    '(prefers-reduced-motion: reduce)',
    '(forced-colors: active)']),
  'proof media layer order drifted');

// Property names per layer, in source order.
// Values carry no bare colon, so the name is
// the identifier before each declaration colon.
const perLayer = layers.map(([, body]) =>
  [...body.matchAll(/([a-z-]+)\s*:[^;{}]+;/g)]
    .map(([, prop]) => prop));
const uniquePerLayer = perLayer.map(
  props => [...new Set(props)]);

// (1) exact incidence census: 32 unique
//     properties, partitioned [30, 5, 1, 1, 6]
//     unique per layer. A property moved
//     between layers changes when it may act,
//     not merely how often it is declared.
assert(JSON.stringify(uniquePerLayer.map(p => p.length)) ===
  JSON.stringify([30, 5, 1, 1, 6]),
  'proof per-layer unique property census drifted');
const unique = [...new Set(perLayer.flat())];
assert(unique.length === 32,
  'proof must carry exactly 32 unique properties');

// (2) exact conditional property sets, in
//     first-use order: narrow reflows layout
//     only, contrast promotes colour only,
//     reduced-motion stills transition only,
//     forced-colors repaints border, outline
//     and shadow only -- no layer reaches for
//     a property outside its remit.
assert(JSON.stringify(uniquePerLayer[1]) === JSON.stringify(
  ['padding', 'grid-template-columns', 'gap',
    'max-width', 'font-size']),
  'proof narrow property set drifted');
assert(JSON.stringify(uniquePerLayer[2]) ===
  JSON.stringify(['color']),
  'proof contrast property set drifted');
assert(JSON.stringify(uniquePerLayer[3]) ===
  JSON.stringify(['transition']),
  'proof reduced-motion property set drifted');
assert(JSON.stringify(uniquePerLayer[4]) === JSON.stringify(
  ['border-color', 'box-shadow', 'outline',
    'outline-offset', 'border-inline-start-color',
    'outline-color']),
  'proof forced-colors property set drifted');

// (3) debut rule: narrow, contrast and
//     reduced-motion only revisit properties
//     the base layer already uses, so the
//     owner judges them in the default render.
//     Forced-colors alone debuts properties,
//     exactly the two -color longhands that
//     repaint the rails and focus ring while
//     leaving every width and offset judged.
const base = new Set(uniquePerLayer[0]);
for (const layer of uniquePerLayer.slice(1, 4)) {
  for (const prop of layer) {
    assert(base.has(prop),
      'proof property debuts outside base: ' + prop);
  }
}
assert(JSON.stringify(uniquePerLayer[4]
    .filter(prop => !base.has(prop))) ===
  JSON.stringify(['border-inline-start-color',
    'outline-color']),
  'proof forced-colors debut properties drifted');

// (4) layer-span histogram: 21 properties
//     live in one layer (19 base-only plus
//     the two forced-colors longhands), 11
//     span exactly two layers, and none
//     spans three or more, so no property is
//     fought over by competing conditions.
const span = {};
for (const prop of unique) {
  span[prop] = uniquePerLayer.filter(
    layer => layer.includes(prop)).length;
}
const hist = [1, 2, 3].map(
  n => unique.filter(prop => span[prop] === n).length);
assert(JSON.stringify(hist) === JSON.stringify([21, 11, 0]),
  'proof property layer-span histogram drifted');
assert(JSON.stringify(unique.filter(
    prop => span[prop] === 2).sort()) ===
  JSON.stringify(['border-color', 'box-shadow',
    'color', 'font-size', 'gap',
    'grid-template-columns', 'max-width',
    'outline', 'outline-offset', 'padding',
    'transition'].sort()),
  'proof two-layer property set drifted');
assert(unique.filter(prop => span[prop] === 1 &&
    base.has(prop)).length === 19,
  'proof base-only property count drifted');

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

console.log('page-proof-main-design45-ok');
