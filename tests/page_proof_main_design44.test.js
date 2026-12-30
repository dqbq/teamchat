'use strict';
/* PAGE proof-piece selector layer-incidence guard
   (design-44, opinion posted upgrade-lab, owner
   #1566 verdict gate): PROOF ONLY -- premium
   design verdict pending, so no live look change:
   no PAGE edit, no staged proof-main.css edit.
   Distinct from design-43 (token layer-spend),
   design-42 (token families), design-40 (block
   grouping), design-39 (selector census and
   specificity) and design-36 (conditional-layer
   inventory): this pins WHICH selectors each
   @media layer may restyle. All 23 unique
   selectors debut in the base screen layer; the
   four conditional layers only revisit selectors
   the owner already judges in the default
   rendering, so no element can appear styled
   only under a condition. The message card .m is
   the sole selector spanning four layers (base,
   narrow, reduced-motion, forced-colors);
   header and .card span three; eight selectors
   are base-only and never restyled. Token-only,
   no raw hex/emoji, composer untouched (ui
   lane). Static guard; CI judge, no local build. */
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

// Selector instances per layer, in source order:
// a comma list contributes one instance each.
const perLayer = layers.map(([, body]) =>
  [...body.matchAll(/([^{}]+)\{[^{}]*\}/g)]
    .flatMap(([, prelude]) => prelude.split(',')
      .map(sel => sel.trim().replace(/\s+/g, ' '))));

// (1) exact incidence census: 43 instances over
//     23 unique selectors, partitioned by layer.
//     A selector moved between layers changes
//     when it is restyled, not merely how often.
assert(JSON.stringify(perLayer.map(s => s.length)) ===
  JSON.stringify([24, 5, 3, 2, 9]),
  'proof per-layer selector census drifted');
const unique = [...new Set(perLayer.flat())];
assert(unique.length === 23,
  'proof must carry exactly 23 unique selectors');

// (2) the base layer owns the whole selector
//     vocabulary: every conditional selector
//     already debuts there, so the owner judges
//     each styled element in the default render.
const base = new Set(perLayer[0]);
assert(base.size === 23,
  'proof base layer must carry all 23 selectors');
for (const layer of perLayer.slice(1)) {
  for (const sel of layer) {
    assert(base.has(sel),
      'proof selector debuts outside base: ' + sel);
  }
}
// Only .tc-order-card repeats inside one layer
// (shared item padding, then its own rail rule).
assert(perLayer[0].filter(
  sel => sel === '.tc-order-card').length === 2,
  'proof base .tc-order-card must appear twice');
for (const layer of perLayer.slice(1)) {
  assert(new Set(layer).size === layer.length,
    'proof conditional layer repeats a selector');
}

// (3) exact conditional revisit sets: narrow
//     reflows chrome and cards, contrast only
//     promotes the three muted meta selectors,
//     reduced-motion stills the two transitioning
//     selectors, forced-colors repaints rails,
//     borders and the focus ring -- nothing else.
assert(JSON.stringify(perLayer[1]) === JSON.stringify(
  ['header', 'main', '.card', '.m',
    '.tc-msg--owner .tc-msg__body']),
  'proof narrow selector set drifted');
assert(JSON.stringify(perLayer[2]) === JSON.stringify(
  ['.card h3', '.tc-app-header__sub', '.tc-msg__id']),
  'proof contrast selector set drifted');
assert(JSON.stringify(perLayer[3]) === JSON.stringify(
  ['.room', '.m']),
  'proof reduced-motion selector set drifted');
assert(JSON.stringify(perLayer[4]) === JSON.stringify(
  ['header', '.card', '.m', '.item',
    '.tc-order-card', '.room.on', '.tc-msg--owner',
    '.tc-msg--order', '.m:focus-within']),
  'proof forced-colors selector set drifted');

// (4) layer-span histogram: 8 selectors are
//     base-only, 12 span two layers, header and
//     .card span three, and .m alone spans four.
//     No selector is restyled by every layer, so
//     each condition keeps a narrow remit.
const span = {};
for (const sel of unique) {
  span[sel] = perLayer.filter(
    layer => layer.includes(sel)).length;
}
const hist = [1, 2, 3, 4].map(
  n => unique.filter(sel => span[sel] === n).length);
assert(JSON.stringify(hist) === JSON.stringify([8, 12, 2, 1]),
  'proof selector layer-span histogram drifted');
assert(span['.m'] === 4 && span.header === 3 &&
  span['.card'] === 3,
  'proof widest-spanning selectors drifted');
assert(JSON.stringify(unique.filter(
    sel => span[sel] === 1).sort()) ===
  JSON.stringify(['#log', '.card .tc-room-header__title',
    '.m .tc-msg__body', '.m:hover',
    '.tc-app-header__title', '.tc-msg__agent',
    '.room:hover', 'body'].sort()),
  'proof base-only selector set drifted');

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

console.log('page-proof-main-design44-ok');
