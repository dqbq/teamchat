'use strict';
/* PAGE proof literal precision/magnitude guard
   (design-55, leader #2970, opinion upgrade-lab,
   owner #1566 HELD): PROOF ONLY, no PAGE/staged
   edit, no live look change. Distinct from 54
   (unit), 53 (sign), 52 (shorthand), 51
   (inheritance), 50 (value form), 38 (values):
   none classify by DECIMAL precision or
   magnitude band. 36/46 integers; 10 fractions
   = 5 line-heights + 5 trackings, <=3 places,
   subunit without leading zero. 1.55->1.555 or
   72ch->720ch retunes type/measure silently.
   Composer untouched. CI judge. */
const assert = require('assert');
const fs = require('fs');
const eq = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');
for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}
const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');
const layers = [];
for (const m of bare.matchAll(/@media([^{]+)\{/g)) {
  let depth = 1, j = m.index + m[0].length;
  const start = j;
  while (depth > 0) {
    if (bare[j] === '{') depth += 1;
    else if (bare[j] === '}') depth -= 1;
    j += 1;
  }
  layers.push([m[1].trim().replace(/\s+/g, ' '), bare.slice(start, j - 1)]);
}
assert(eq(layers.map(([n]) => n),
  ['screen', 'screen and (max-width: 900px)', '(prefers-contrast: more)',
   '(prefers-reduced-motion: reduce)', '(forced-colors: active)']),
  'proof media layer order drifted');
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
assert(blocks.length === 35, 'proof rule count drifted');
const decls = blocks.flatMap(([layer, sel, rows]) =>
  rows.map(([prop, value]) => [layer, sel, prop, value]));
assert(decls.length === 104, 'proof declaration count drifted');
assert((bare.match(/var\(--tc-/g) || []).length === 75,
  'proof token-reference census drifted');
// Strip var(...): token names carry digits.
const stripVar = value => {
  let out = '';
  for (let i = 0; i < value.length;) {
    if (value.startsWith('var(', i)) {
      let depth = 1; i += 4;
      while (depth > 0) {
        if (value[i] === '(') depth += 1;
        else if (value[i] === ')') depth -= 1;
        i += 1;
      }
      out += 'VAR';
    } else { out += value[i]; i += 1; }
  }
  return out;
};
const NUM = /[+-]?(?:\d+\.?\d*|\.\d+)([a-z%]+)?/g;
const literals = value => [...stripVar(value).matchAll(NUM)]
  .map(m => [m[0], m[1] || 'unitless',
    m[1] ? m[0].slice(0, -m[1].length) : m[0]]);
const all = decls.flatMap(([layer, sel, prop, value]) =>
  literals(value).map(([tok, unit, core]) => [layer, sel, prop, tok, unit, core]));
assert(all.length === 46, 'proof literal count drifted');
const places = core => core.includes('.') ? core.split('.')[1].length : 0;
// Decimal places: 36 integer, 2x1, 7x2, 1x3.
assert(eq([0, 1, 2, 3].map(dp =>
  all.filter(x => places(x[5]) === dp).length), [36, 2, 7, 1]) &&
  all.every(x => places(x[5]) <= 3), 'decimal-place census drifted');
assert(eq([0, 1, 2, 3, 4].map(layer => [0, 1, 2, 3].map(dp =>
  all.filter(x => x[0] === layer && places(x[5]) === dp).length)),
  [[30, 2, 7, 1], [4, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0], [2, 0, 0, 0]]),
  'per-layer decimal-place census drifted');
// Fractions: base layer only, leading/tracking.
assert(eq(all.filter(x => x[5].includes('.'))
  .map(x => [x[0], x[1], x[2], x[3]]), [
    [0, 'body', 'line-height', '1.55'],
    [0, 'body', 'letter-spacing', '.005em'],
    [0, '.tc-app-header__title', 'letter-spacing', '-.02em'],
    [0, '.tc-app-header__title', 'line-height', '1.15'],
    [0, '.card h3', 'letter-spacing', '.12em'],
    [0, '.card .tc-room-header__title', 'letter-spacing', '-.01em'],
    [0, '.m', 'line-height', '1.55'],
    [0, '.tc-msg__agent', 'letter-spacing', '.02em'],
    [0, '.tc-msg--owner .tc-msg__body', 'line-height', '1.6'],
    [0, '.item, .tc-order-card', 'line-height', '1.5'],
  ]), 'proof fraction sites drifted');
// px/%/fr/ch always integer; em 4x2dp + 1x3dp.
assert(all.filter(x => ['px', '%', 'fr', 'ch'].includes(x[4]))
    .every(x => !x[5].includes('.')) &&
  eq(all.filter(x => x[4] === 'em').map(x => places(x[5])).sort(),
    [2, 2, 2, 2, 3]), 'per-unit precision split drifted');
// Spelling: subunit omits leading zero (5, all
// tracking); no 0.x, trailing-zero or exponent.
assert(eq(all.filter(x => /^[+-]?\./.test(x[5]))
  .map(x => [x[1], x[2], x[3]]), [
    ['body', 'letter-spacing', '.005em'],
    ['.tc-app-header__title', 'letter-spacing', '-.02em'],
    ['.card h3', 'letter-spacing', '.12em'],
    ['.card .tc-room-header__title', 'letter-spacing', '-.01em'],
    ['.tc-msg__agent', 'letter-spacing', '.02em'],
  ]) && all.every(x => !/^[+-]?0\./.test(x[5]) &&
    !/\.\d*0$/.test(x[5]) && !/[eE]/.test(x[5])),
  'fraction spelling discipline drifted');
// Digit widths: integer part 0-4, total 1-4.
const intD = c => c.replace(/^[+-]/, '').split('.')[0].length;
const allD = c => (c.match(/\d/g) || []).length;
assert(eq([0, 1, 2, 3, 4].map(n =>
  all.filter(x => intD(x[5]) === n).length), [5, 30, 2, 8, 1]) &&
  eq([1, 2, 3, 4].map(n =>
    all.filter(x => allD(x[5]) === n).length), [25, 8, 12, 1]),
  'digit-width census drifted');
// Magnitude bands (absolute): zero/subunit/one/
// single/tens/hundreds/thousands, per layer too.
const BANDS = ['zero', 'subunit', 'one', 'single', 'tens',
  'hundreds', 'thousands'];
const band = core => {
  const x = Math.abs(parseFloat(core));
  return x === 0 ? 'zero' : x < 1 ? 'subunit' : x === 1 ? 'one'
    : x < 10 ? 'single' : x < 100 ? 'tens'
    : x < 1000 ? 'hundreds' : 'thousands';
};
assert(eq(BANDS.map(n => all.filter(x => band(x[5]) === n).length),
  [8, 5, 11, 11, 2, 8, 1]), 'magnitude-band census drifted');
assert(eq([0, 1, 2, 3, 4].map(layer => BANDS.map(n =>
  all.filter(x => x[0] === layer && band(x[5]) === n).length)),
  [[7, 5, 9, 9, 2, 7, 1], [1, 0, 2, 0, 0, 1, 0], [0, 0, 0, 0, 0, 0, 0],
   [0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 2, 0, 0, 0]]),
  'per-layer magnitude-band census drifted');
// Band ownership: subunit tracking-only,
// tens/thousands measure-only, hundreds led by
// font-weight, one led by border/font-size.
const propsIn = name => {
  const counts = {};
  for (const x of all) if (band(x[5]) === name)
    counts[x[2]] = (counts[x[2]] || 0) + 1;
  return counts;
};
assert(eq(propsIn('subunit'), { 'letter-spacing': 5 }) &&
  eq(propsIn('tens'), { 'max-width': 2 }) &&
  eq(propsIn('thousands'), { 'max-width': 1 }) &&
  propsIn('hundreds')['font-weight'] === 5 &&
  propsIn('one').border === 4 && propsIn('one')['font-size'] === 4,
  'magnitude-band property ownership drifted');
assert(eq(all.filter(x => band(x[5]) === 'thousands')
    .map(x => [x[0], x[1], x[2], x[3]]),
    [[0, 'main', 'max-width', '1440px']]) &&
  eq(all.filter(x => band(x[5]) === 'tens')
    .map(x => [x[1], x[2], x[3]]),
    [['.m', 'max-width', '72ch'], ['.m', 'max-width', '94%']]),
  'tens/thousands sites drifted');
// No declaration mixes integer+fraction; blocks
// 15 numberless/12 integer/2 fraction/6 mixed.
const shapeOf = cores => cores.length === 0 ? 'numberless'
  : cores.every(c => c.includes('.')) ? 'fraction-only'
  : cores.every(c => !c.includes('.')) ? 'integer-only' : 'mixed';
const tally = keys => {
  const counts = {};
  for (const k of keys) counts[k] = (counts[k] || 0) + 1;
  return counts;
};
assert(eq(Object.entries(tally(decls.map(d =>
    shapeOf(literals(d[3]).map(x => x[2]))))).sort(),
    Object.entries({ numberless: 64, 'integer-only': 30,
      'fraction-only': 10 }).sort()),
  'declaration precision shape drifted');
assert(eq(Object.entries(tally(blocks.map(b =>
    shapeOf(b[2].flatMap(r => literals(r[1]).map(x => x[2])))))).sort(),
    Object.entries({ numberless: 15, 'integer-only': 12,
      'fraction-only': 2, mixed: 6 }).sort()),
  'block precision shape drifted');
assert(new Set(all.map(x => x[5])).size === 24 &&
  new Set(all.map(x => x[3])).size === 25,
  'distinct core/token census drifted');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design55-ok');
