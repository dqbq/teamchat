'use strict';
/* PAGE proof-piece literal unit/dimension guard
   (design-54, leader permission #2934, opinion
   upgrade-lab, owner #1566 gate HELD): PROOF ONLY,
   no PAGE/staged edit, no live look/CSS/layout
   change. Distinct from design-53 (sign), 52
   (shorthand reset), 51 (inheritance), 50 (value
   form), 38 (literal values): none classify by
   UNIT. Of 46 literals 19 are unitless, 16 px,
   5 em, 3 %, 2 fr, 1 ch -- no rem/viewport/time/
   angle unit at all. A stray unit swap (em->px
   tracking, %->px measure) breaks scaling with
   no property or sign change, so dimension is
   its own facet. Composer untouched. CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');
for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}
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
// Strip var(...) first: token names carry digits
// and hyphens a naive unit scan would misread.
assert((bare.match(/var\(--tc-/g) || []).length === 75,
  'proof token-reference census drifted');
const stripVar = value => {
  let out = '';
  for (let i = 0; i < value.length;) {
    if (value.startsWith('var(', i)) {
      let depth = 1;
      i += 4;
      while (depth > 0) {
        if (value[i] === '(') depth += 1;
        else if (value[i] === ')') depth -= 1;
        i += 1;
      }
      out += 'VAR';
    } else {
      out += value[i];
      i += 1;
    }
  }
  return out;
};
const NUM = /[+-]?(?:\d+\.?\d*|\.\d+)([a-z%]+)?/g;
const literals = value => [...stripVar(value).matchAll(NUM)]
  .map(m => [m[0], m[1] || 'unitless']);
const all = decls.flatMap(([layer, selector, prop, value]) =>
  literals(value).map(([token, unit]) => [layer, selector, prop, token, unit]));
const UNITS = ['unitless', 'px', 'em', '%', 'fr', 'ch'];
assert(all.length === 46 &&
  JSON.stringify(UNITS.map(unit =>
    all.filter(([, , , , at]) => at === unit).length)) ===
    JSON.stringify([19, 16, 5, 3, 2, 1]),
  'proof literal unit census drifted');
assert(JSON.stringify([...new Set(all.map(([, , , , unit]) => unit))].sort()) ===
  JSON.stringify(['%', 'ch', 'em', 'fr', 'px', 'unitless']),
  'proof unit vocabulary drifted (rem/viewport/time entered?)');
assert(JSON.stringify([0, 1, 2, 3, 4].map(layer => UNITS.map(unit =>
  all.filter(([at, , , , of]) => at === layer && of === unit).length))) ===
  JSON.stringify([[18, 13, 5, 2, 1, 1], [1, 1, 0, 1, 1, 0],
    [0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0], [0, 2, 0, 0, 0, 0]]),
  'proof per-layer unit census drifted');
// Dimension classes: 16 absolute px, 6 font-relative
// (5 em + 1 ch), 5 container/grid-relative (3 % + 2 fr).
assert(all.filter(([, , , , unit]) => unit === 'px').length === 16 &&
  all.filter(([, , , , unit]) =>
    unit === 'em' || unit === 'ch').length === 6 &&
  all.filter(([, , , , unit]) =>
    unit === '%' || unit === 'fr').length === 5,
  'proof dimension-class split drifted');
// Declaration unit sets: 64 numberless, 37 single-unit,
// only 3 multi-unit (the two grid floors, message measure).
const unitSet = value =>
  [...new Set(literals(value).map(([, unit]) => unit))].sort().join('+');
const setCount = {};
for (const [, , , value] of decls) {
  const key = unitSet(value) || 'none';
  setCount[key] = (setCount[key] || 0) + 1;
}
assert(JSON.stringify(Object.entries(setCount).sort()) ===
  JSON.stringify(Object.entries({
    'none': 64, 'unitless': 15, 'px': 15, 'em': 5, '%': 2,
    'fr+px+unitless': 1, '%+ch': 1, 'fr+unitless': 1,
  }).sort()), 'proof declaration unit-set census drifted');
assert(JSON.stringify(decls.filter(([, , , value]) =>
  unitSet(value).includes('+'))
  .map(([layer, selector, prop, value]) => [layer, selector, prop, value])) ===
  JSON.stringify([
    [0, 'main', 'grid-template-columns',
      'var(--tc-sidebar-w) minmax(0, 1fr) 300px'],
    [0, '.m', 'max-width', 'min(72ch, 94%)'],
    [1, 'main', 'grid-template-columns', 'minmax(0, 1fr)'],
  ]), 'proof multi-unit sites drifted');
// Unit/property exclusivity: em is tracking-only,
// fr grid-only, ch and % measure-only.
const propsOf = unit => [...new Set(all
  .filter(([, , , , at]) => at === unit).map(([, , prop]) => prop))].sort();
assert(JSON.stringify(propsOf('em')) === JSON.stringify(['letter-spacing']) &&
  JSON.stringify(propsOf('fr')) ===
    JSON.stringify(['grid-template-columns']) &&
  JSON.stringify(propsOf('ch')) === JSON.stringify(['max-width']) &&
  JSON.stringify(propsOf('%')) === JSON.stringify(['max-width']),
  'proof relative-unit property exclusivity drifted');
assert(JSON.stringify(propsOf('px')) === JSON.stringify([
  'border', 'border-bottom', 'border-inline-start', 'font-size',
  'grid-template-columns', 'max-width', 'outline', 'outline-offset']) &&
  JSON.stringify(propsOf('unitless')) === JSON.stringify([
    'box-shadow', 'font-weight', 'grid-template-columns', 'line-height',
    'margin', 'top', 'z-index']),
  'proof px/unitless property sets drifted');
// Distinct spellings per unit; px is hairline-led
// (9x 1px), em never whole, unitless fractions are
// exactly the 5 line-heights.
const spellings = unit => [...new Set(all
  .filter(([, , , , at]) => at === unit).map(([, , , token]) => token))].sort();
assert(JSON.stringify(UNITS.map(spellings)) === JSON.stringify([
  ['0', '1.15', '1.5', '1.55', '1.6', '5', '650', '700', '750', '800'],
  ['-2px', '1440px', '1px', '2px', '300px', '3px'],
  ['-.01em', '-.02em', '.005em', '.02em', '.12em'],
  ['100%', '94%'], ['1fr'], ['72ch'],
]), 'proof per-unit spelling sets drifted');
assert(all.filter(([, , , token]) => token === '1px').length === 9 &&
  all.filter(([, , , , unit]) => unit === 'em')
    .every(([, , , token]) => token.includes('.')) &&
  all.filter(([, , , token, unit]) =>
    unit !== 'em' && unit !== 'unitless' && token.includes('.')).length === 0,
  'proof fractional-literal unit split drifted');
assert(JSON.stringify(all.filter(([, , , token, unit]) =>
  unit === 'unitless' && token.includes('.'))
  .map(([, selector, prop, token]) => [selector, prop, token])) ===
  JSON.stringify([
    ['body', 'line-height', '1.55'],
    ['.tc-app-header__title', 'line-height', '1.15'],
    ['.m', 'line-height', '1.55'],
    ['.tc-msg--owner .tc-msg__body', 'line-height', '1.6'],
    ['.item, .tc-order-card', 'line-height', '1.5'],
  ]), 'proof unitless-fraction sites drifted');
const shape = {};
for (const [, , rows] of blocks) {
  const key = [...new Set(rows.flatMap(([, value]) =>
    literals(value).map(([, unit]) => unit)))].sort().join('+') || 'none';
  shape[key] = (shape[key] || 0) + 1;
}
assert(JSON.stringify(Object.entries(shape).sort()) ===
  JSON.stringify(Object.entries({
    'none': 15, 'px': 6, 'em+unitless': 4, 'px+unitless': 2,
    'unitless': 2, '%': 2, 'fr+px+unitless': 1,
    'em+px+unitless': 1, '%+ch+px+unitless': 1, 'fr+unitless': 1,
  }).sort()), 'proof block unit shape drifted');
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
console.log('page-proof-main-design54-ok');
