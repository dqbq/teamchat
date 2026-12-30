'use strict';
/* PAGE proof-piece signed-literal polarity guard
   (design-53, leader permission 20:39, opinion
   upgrade-lab, owner #1566 gate HELD): PROOF ONLY,
   no PAGE/staged edit, no live look/CSS/layout
   change. Distinct from design-52 (shorthand
   reset), 51 (inheritance), 50 (value form), 49
   (repeats), 38 (literal values): none classify
   by SIGN. Only 3 of 104 declarations carry a
   negative literal (two title trackings, one
   forced-colors outline pulled inside its card);
   6 bear zero, 31 positive-only, 64 numberless
   (token/keyword paint). A stray minus flips
   tracking, offset or shadow direction with no
   property change, so polarity is its own facet.
   Composer untouched. CI judge, no local build. */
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
// Strip var(...) first: 26 of 75 token refs carry
// a digit (--tc-space-1) a naive scan reads as minus.
assert((bare.match(/var\(--tc-/g) || []).length === 75 &&
  (bare.match(/var\(--tc-[a-z-]*\d/g) || []).length === 26,
  'proof token-reference digit census drifted');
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
const NUM = /[+-]?(?:\d+\.?\d*|\.\d+)(?:[a-z%]+)?/g;
const tokens = value => stripVar(value).match(NUM) || [];
const sign = token => Math.sign(parseFloat(token));
const category = value => {
  const found = tokens(value).map(sign);
  if (found.includes(-1)) return 'negative';
  if (found.includes(0)) return 'zero';
  return found.length ? 'positive' : 'numberless';
};
// Precedence negative > zero > positive > numberless.
const CATS = ['negative', 'zero', 'positive', 'numberless'];
assert(JSON.stringify(CATS.map(cat =>
  decls.filter(([, , , value]) => category(value) === cat).length)) ===
  JSON.stringify([3, 6, 31, 64]), 'proof polarity split drifted');
assert(JSON.stringify([0, 1, 2, 3, 4].map(layer => CATS.map(cat =>
  decls.filter(([at, , , value]) =>
    at === layer && category(value) === cat).length))) ===
  JSON.stringify([[2, 5, 28, 51], [0, 1, 2, 5], [0, 0, 0, 1],
    [0, 0, 0, 1], [1, 0, 1, 6]]),
  'proof per-layer polarity census drifted');
// 46 literals: 3 negative, 8 bare unitless zero, 35 positive.
const all = decls.flatMap(([, , , value]) => tokens(value));
assert(all.length === 46 &&
  JSON.stringify([-1, 0, 1].map(want =>
    all.filter(token => sign(token) === want).length)) ===
    JSON.stringify([3, 8, 35]), 'proof literal sign census drifted');
assert(all.filter(token => sign(token) === 0)
  .every(token => token === '0'), 'proof zero spelling drifted');
assert(JSON.stringify(all.filter(token => sign(token) === -1)) ===
  JSON.stringify(['-.02em', '-.01em', '-2px']),
  'proof negative literal set drifted');
assert(!all.some(token => token.startsWith('+')) &&
  !decls.some(([, , , value]) => /\d[eE][+-]?\d/.test(stripVar(value))),
  'proof unary-plus/exponent literal entered');
// Minus sites named; tracking alone flips sign.
assert(JSON.stringify(decls
  .filter(([, , , value]) => category(value) === 'negative')
  .map(([layer, selector, prop, value]) =>
    [layer, selector, prop, value])) === JSON.stringify([
    [0, '.tc-app-header__title', 'letter-spacing', '-.02em'],
    [0, '.card .tc-room-header__title', 'letter-spacing', '-.01em'],
    [4, '.room.on', 'outline-offset', '-2px'],
  ]), 'proof negative sites drifted');
assert(JSON.stringify(decls.filter(([, , prop]) =>
  prop === 'letter-spacing')
  .map(([, selector, , value]) => [selector, value])) ===
  JSON.stringify([
    ['body', '.005em'],
    ['.tc-app-header__title', '-.02em'],
    ['.card h3', '.12em'],
    ['.card .tc-room-header__title', '-.01em'],
    ['.tc-msg__agent', '.02em'],
  ]), 'proof letter-spacing polarity drifted');
assert(JSON.stringify(decls
  .filter(([, , , value]) => category(value) === 'zero')
  .map(([layer, selector, prop]) => [layer, selector, prop])) ===
  JSON.stringify([
    [0, 'header', 'top'],
    [0, 'main', 'grid-template-columns'],
    [0, '.card h3', 'margin'],
    [0, '.card .tc-room-header__title', 'margin'],
    [0, '.room.on', 'box-shadow'],
    [1, 'main', 'grid-template-columns'],
  ]), 'proof zero sites drifted');
assert(decls.every(([, , , value]) => {
  const found = tokens(value).map(sign);
  return !(found.includes(-1) && found.includes(0));
}), 'proof declaration mixes minus and zero');
assert(JSON.stringify(decls.filter(([, , , value]) => {
  const found = tokens(value).map(sign);
  return found.includes(0) && found.includes(1);
}).map(([layer, selector, prop]) => [layer, selector, prop])) ===
  JSON.stringify([
    [0, 'main', 'grid-template-columns'],
    [1, 'main', 'grid-template-columns'],
  ]), 'proof zero/positive mixing drifted');
assert(JSON.stringify(decls
  .filter(([, , , value]) => stripVar(value).includes('+'))
  .map(([layer, selector, prop, value]) =>
    [layer, selector, prop, value])) === JSON.stringify([
    [0, '.card .tc-room-header__title', 'font-size',
      'calc(var(--tc-font-size-lg) + 1px)'],
    [0, '.room', 'font-size', 'calc(var(--tc-font-size-md) + 1px)'],
    [0, '.m', 'font-size', 'calc(var(--tc-font-size-md) + 1px)'],
    [1, '.tc-msg--owner .tc-msg__body', 'font-size',
      'calc(var(--tc-font-size-md) + 1px)'],
  ]), 'proof calc-plus sites drifted');
const shape = {};
for (const [, , rows] of blocks) {
  const key = [...new Set(rows.map(([, value]) => category(value)))]
    .sort().join('+');
  shape[key] = (shape[key] || 0) + 1;
}
assert(JSON.stringify(Object.entries(shape).sort()) ===
  JSON.stringify(Object.entries({
  'numberless': 15,
  'numberless+positive': 9,
  'numberless+positive+zero': 4,
  'positive': 3,
  'negative+numberless+positive': 2,
  'negative+numberless+positive+zero': 1,
  'numberless+zero': 1,
}).sort()), 'proof block polarity shape drifted');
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
console.log('page-proof-main-design53-ok');
