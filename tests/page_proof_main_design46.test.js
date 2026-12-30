'use strict';
/* PAGE proof-piece selector-property pair
   layer-incidence guard (design-46, leader
   #2605, opinion #2614, owner #1566 verdict
   gate): PROOF ONLY -- premium design verdict
   pending, so no live look change: no PAGE
   edit, no staged proof-main.css edit.
   Distinct from design-44 (which selectors
   each layer may restyle) and design-45
   (which properties each layer may touch):
   this pins WHICH selector-property PAIRS
   each @media layer may declare. Knowing a
   selector and a property separately appear
   in a layer does not say that layer may
   join them. Narrow, contrast and reduced-
   motion only revisit pairs the base layer
   already declares, so the owner judges
   every joined pair in the default render.
   Forced-colors alone debuts pairs, exactly
   the 13 repaint pairs that hand borders,
   rails, outlines and shadows to system
   colours; its only revisits are the three
   box-shadow pairs it switches off. No pair
   is declared twice inside one layer, so
   within-layer cascade order never decides
   a pair, and no pair spans three layers.
   Token-only, no raw hex/emoji, composer
   untouched (ui lane). Static guard; CI
   judge, no local build. */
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

// Selector-property pairs per layer, in source
// order: a comma selector list joins each of
// its selectors with each declared property.
const perLayer = layers.map(([, body]) => {
  const pairs = [];
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)\}/g)) {
    const selectors = rule[1].split(',')
      .map(s => s.trim()).filter(Boolean);
    const props = rule[2].split(';')
      .filter(d => d.includes(':'))
      .map(d => d.split(':')[0].trim());
    for (const selector of selectors) {
      for (const prop of props) {
        pairs.push(selector + '|' + prop);
      }
    }
  }
  return pairs;
});

// (1) exact pair census: 119 pair instances,
//     103 unique, partitioned [90, 8, 3, 2, 16]
//     per layer, with no pair repeated inside
//     a layer -- a repeated pair would make
//     the later declaration silently win.
assert(JSON.stringify(perLayer.map(p => p.length)) ===
  JSON.stringify([90, 8, 3, 2, 16]),
  'proof per-layer pair census drifted');
for (const pairs of perLayer) {
  assert(new Set(pairs).size === pairs.length,
    'proof pair repeated inside one layer');
}
const unique = [...new Set(perLayer.flat())];
assert(unique.length === 103,
  'proof must carry exactly 103 unique pairs');

// (2) debut rule: narrow, contrast and
//     reduced-motion only revisit base pairs,
//     so no joined pair appears solely under
//     a condition the owner has not judged.
const base = new Set(perLayer[0]);
for (const pairs of perLayer.slice(1, 4)) {
  for (const pair of pairs) {
    assert(base.has(pair),
      'proof pair debuts outside base: ' + pair);
  }
}

// (3) forced-colors is the sole debut layer:
//     exactly 13 debut pairs, the repaint
//     joins handing borders, rails, outlines
//     and shadows to system colours, and its
//     only base revisits are the three
//     box-shadow pairs it switches off.
assert(JSON.stringify(perLayer[4]
    .filter(pair => !base.has(pair)).sort()) ===
  JSON.stringify(['.card|border-color',
    '.item|border-color', '.item|box-shadow',
    '.m:focus-within|outline-color',
    '.m|border-color', '.m|box-shadow',
    '.room.on|outline', '.room.on|outline-offset',
    '.tc-msg--order|border-inline-start-color',
    '.tc-msg--owner|border-inline-start-color',
    '.tc-order-card|border-color',
    '.tc-order-card|box-shadow',
    'header|border-color']),
  'proof forced-colors debut pairs drifted');
assert(JSON.stringify(perLayer[4]
    .filter(pair => base.has(pair)).sort()) ===
  JSON.stringify(['.card|box-shadow',
    '.room.on|box-shadow', 'header|box-shadow']),
  'proof forced-colors revisit pairs drifted');

// (4) layer-span histogram: 87 pairs live in
//     one layer, 16 span exactly two, none
//     spans three or more, so no pair is
//     fought over by competing conditions.
const span = {};
for (const pair of unique) {
  span[pair] = perLayer.filter(
    pairs => pairs.includes(pair)).length;
}
const hist = [1, 2, 3].map(
  n => unique.filter(pair => span[pair] === n).length);
assert(JSON.stringify(hist) === JSON.stringify([87, 16, 0]),
  'proof pair layer-span histogram drifted');
assert(JSON.stringify(unique
    .filter(pair => span[pair] === 2).sort()) ===
  JSON.stringify(['.card h3|color',
    '.card|box-shadow', '.card|padding',
    '.m|max-width', '.m|padding', '.m|transition',
    '.room.on|box-shadow', '.room|transition',
    '.tc-app-header__sub|color',
    '.tc-msg--owner .tc-msg__body|font-size',
    '.tc-msg__id|color', 'header|box-shadow',
    'header|padding', 'main|gap',
    'main|grid-template-columns', 'main|padding']),
  'proof two-layer pair set drifted');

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

console.log('page-proof-main-design46-ok');
