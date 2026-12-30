'use strict';
/* PAGE proof-piece inherited-property propagation
   guard (design-51, leader permission 20:03,
   opinion posted upgrade-lab, owner #1566 gate):
   PROOF ONLY -- no live look change: no PAGE edit,
   no staged proof-main.css edit. Distinct from
   design-50 (value form), design-49 (repeats),
   design-48 (selector sharing), design-47 (revisit
   values), design-46 (selector-property pairs)
   and design-37 (vocabulary): none classify by
   whether a declaration INHERITS. An inherited
   declaration propagates to every descendant that
   does not override it, so moving color/font-size
   from a leaf to its container repaints a subtree
   never judged as a unit. 37 of 104 declarations
   inherit (8 properties); 67 do not (24). Composer
   untouched. Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');
for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}
// Top-level @media layers, brace-matched, source order.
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
  layers.push([m[1].trim().replace(/\s+/g, ' '), bare.slice(start, j - 1)]);
}
assert(JSON.stringify(layers.map(([name]) => name)) === JSON.stringify(
  ['screen', 'screen and (max-width: 900px)', '(prefers-contrast: more)',
   '(prefers-reduced-motion: reduce)', '(forced-colors: active)']),
  'proof media layer order drifted');
// Blocks [layer, selector, [[property, value]...]], source order.
const blocks = [];
layers.forEach(([, body], layer) => {
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)\}/g)) {
    const rows = [];
    for (const part of rule[2].split(';')) {
      if (!part.includes(':')) continue;
      const at = part.indexOf(':');
      rows.push([part.slice(0, at).trim(),
        part.slice(at + 1).trim().replace(/\s+/g, ' ')]);
    }
    blocks.push([layer, rule[1].trim().replace(/\s+/g, ' '), rows]);
  }
});
assert(blocks.length === 35, 'proof rule count drifted: ' + blocks.length);
const decls = blocks.flatMap(([layer, selector, rows]) =>
  rows.map(([prop, value]) => [layer, selector, prop, value]));
assert(decls.length === 104,
  'proof declaration count drifted: ' + decls.length);
// Inheritance classification exhaustive over the judged
// vocabulary: every property named on exactly one side,
// so a new property cannot enter unclassified and
// silently start (or stop) propagating. Exact counts.
const INHERITED = {
  'color': 8, 'font-family': 1, 'font-size': 10, 'font-weight': 5,
  'letter-spacing': 5, 'line-height': 5, 'text-transform': 2,
  'font-variant-numeric': 1,
};
const LOCAL = [
  'align-self', 'background', 'border', 'border-bottom', 'border-color',
  'border-inline-start', 'border-inline-start-color', 'border-radius',
  'box-shadow', 'gap', 'grid-template-columns', 'margin', 'margin-top',
  'max-width', 'min-height', 'outline', 'outline-color', 'outline-offset',
  'padding', 'position', 'scroll-padding-block', 'top', 'transition',
  'z-index',
];
const seen = new Map();
for (const [, , prop] of decls) seen.set(prop, (seen.get(prop) || 0) + 1);
assert(seen.size === 32, 'proof property vocabulary drifted: ' + seen.size);
for (const [prop, count] of Object.entries(INHERITED)) {
  assert(seen.get(prop) === count, 'proof inherited ' + prop + ' drifted');
}
assert(JSON.stringify([...seen.keys()]
  .filter(prop => !(prop in INHERITED)).sort()) === JSON.stringify(LOCAL),
  'proof non-inherited property set drifted');
const inherited = decls.filter(([, , prop]) => prop in INHERITED);
assert(inherited.length === 37 && decls.length - inherited.length === 67,
  'proof inherited/local declaration split drifted');
// Per layer: base carries 35 of 37 propagators; narrow
// reflows type size only, contrast promotes colour only,
// reduced-motion/forced-colors propagate nothing -- they
// switch motion off / hand paint to the OS without
// restyling any subtree's text.
assert(JSON.stringify([0, 1, 2, 3, 4].map(layer => [
  inherited.filter(([at]) => at === layer).length,
  decls.filter(([at]) => at === layer).length,
])) === JSON.stringify([[35, 86], [1, 8], [1, 1], [0, 1], [0, 8]]),
  'proof per-layer inheritance census drifted');
assert(JSON.stringify(inherited.filter(([at]) => at > 0)
  .map(([layer, selector, prop]) => [layer, selector, prop])) ===
  JSON.stringify([
    [1, '.tc-msg--owner .tc-msg__body', 'font-size'],
    [2, '.card h3, .tc-app-header__sub, .tc-msg__id', 'color'],
  ]), 'proof conditional-layer propagation drifted');
// Block shape: 7 pure text-style (all inherit), 7 mixed,
// 21 purely local. Exact incidence names every block
// allowed to restyle descendants; a container gaining
// an inherited declaration is a new root to be judged.
const incidence = blocks.map(([layer, selector, rows]) => [
  layer, selector, rows.filter(([prop]) => prop in INHERITED).length,
  rows.length,
]);
assert(JSON.stringify([
  incidence.filter(([, , n, total]) => n === total).length,
  incidence.filter(([, , n, total]) => n > 0 && n < total).length,
  incidence.filter(([, , n]) => n === 0).length,
]) === JSON.stringify([7, 7, 21]), 'proof block propagation shape drifted');
assert(JSON.stringify(incidence.filter(([, , n]) => n > 0)) ===
  JSON.stringify([
    [0, 'body', 4, 5], [0, '.tc-app-header__title', 4, 4],
    [0, '.tc-app-header__sub', 2, 2], [0, '.card h3', 5, 6],
    [0, '.card .tc-room-header__title', 5, 6], [0, '.room', 2, 7],
    [0, '.room.on', 1, 4], [0, '.m', 3, 9],
    [0, '.tc-msg__agent', 3, 3], [0, '.tc-msg__id', 3, 3],
    [0, '.tc-msg--owner .tc-msg__body', 2, 2],
    [0, '.item, .tc-order-card', 1, 4],
    [1, '.tc-msg--owner .tc-msg__body', 1, 1],
    [2, '.card h3, .tc-app-header__sub, .tc-msg__id', 1, 1],
  ]), 'proof propagation-root incidence drifted');
// Roots: body alone sets the face for the judged tree,
// carrying exactly colour/face/leading/tracking; colour
// rooted only at eight named sites, so no card/header
// container can quietly recolour everything inside it.
const body = blocks.find(([, selector]) => selector === 'body');
assert(JSON.stringify(body[2].filter(([prop]) => prop in INHERITED)
  .map(([prop]) => prop)) === JSON.stringify(
  ['color', 'font-family', 'line-height', 'letter-spacing']),
  'proof body propagation root drifted');
assert(JSON.stringify(decls.filter(([, , prop]) => prop === 'font-family')
  .map(([layer, selector]) => [layer, selector])) ===
  JSON.stringify([[0, 'body']]), 'proof font-family root drifted');
assert(JSON.stringify(decls.filter(([, , prop]) => prop === 'color')
  .map(([layer, selector]) => [layer, selector])) === JSON.stringify([
    [0, 'body'], [0, '.tc-app-header__sub'], [0, '.card h3'],
    [0, '.card .tc-room-header__title'], [0, '.room'], [0, '.m'],
    [0, '.tc-msg__id'],
    [2, '.card h3, .tc-app-header__sub, .tc-msg__id'],
  ]), 'proof colour propagation roots drifted');
// Rarest propagators stay single-purpose: tabular figures
// only on the message id; case transform only shouting
// card headings, room title explicitly opting back out.
assert(JSON.stringify(decls.filter(([, , prop]) =>
  prop === 'font-variant-numeric' || prop === 'text-transform')
  .map(([, selector, prop, value]) => [selector, prop, value])) ===
  JSON.stringify([
    ['.card h3', 'text-transform', 'uppercase'],
    ['.card .tc-room-header__title', 'text-transform', 'none'],
    ['.tc-msg__id', 'font-variant-numeric', 'tabular-nums'],
  ]), 'proof rare propagator sites drifted');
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
console.log('page-proof-main-design51-ok');
