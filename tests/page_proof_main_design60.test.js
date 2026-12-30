'use strict';
/* PAGE proof spacing-scale morphology guard
   (design-60, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 59 (token names), 52 (shorthand
   arity/reset), 43 (token layer spend), 42
   (token families) and 26 (scale values on the
   4px grid, tokens-only spend): none classify
   how tc-space steps SEQUENCE inside one
   declaration -- which steps co-occur, in what
   axis order, bound to which properties. 20 of
   104 declarations spend 26 space refs; every
   multi-step sequence is padding, non-
   descending, block below inline, so swapping
   a pair to inline-tight/block-loose or letting
   step 6 leak into gap/margin would silently
   change the rhythm while scale, name and
   arity counts stay green.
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
// Declarations as [layer, selector, property,
// value], source order; a space declaration is
// one spending at least one tc-space step.
const decls = [];
layers.forEach(([, body], layer) => {
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)\}/g)) {
    const sel = rule[1].trim().replace(/\s+/g, ' ');
    for (const part of rule[2].split(';')) {
      if (!part.includes(':')) continue;
      const at = part.indexOf(':');
      decls.push([layer, sel, part.slice(0, at).trim(),
        part.slice(at + 1).trim().replace(/\s+/g, ' ')]);
    }
  }
});
assert(decls.length === 104, 'proof declaration census drifted');
const stepsOf = value =>
  [...value.matchAll(/var\(--tc-space-([0-9])\)/g)].map(m => +m[1]);
const space = decls.filter(([, , , v]) => stepsOf(v).length > 0)
  .map(([l, s, p, v]) => [l, s, p, v, stepsOf(v)]);
assert(space.length === 20, 'space declaration census drifted');
assert(space.reduce((n, d) => n + d[4].length, 0) === 26,
  'space reference census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  space.filter(([x]) => x === l).length), [15, 5, 0, 0, 0]),
  'per-layer space declaration census drifted');
assert(eq([0, 1, 2, 3, 4].map(l => space
  .filter(([x]) => x === l)
  .reduce((n, d) => n + d[4].length, 0)), [20, 6, 0, 0, 0]),
  'per-layer space reference census drifted');
const tally = list => {
  const c = {};
  for (const n of list) c[n] = (c[n] || 0) + 1;
  return Object.fromEntries(Object.entries(c)
    .sort(([a], [b]) => (a < b ? -1 : 1)));
};
// Step census: 3 is the workhorse, 2 a lone
// breath, 5 never spent, 6 base-padding only.
assert(eq(tally(space.flatMap(d => d[4])),
  { 1: 4, 2: 1, 3: 11, 4: 7, 6: 3 }),
  'space step census drifted');
assert(eq([...new Set(space.flatMap(d => d[4]))].sort(), [1, 2, 3, 4, 6]),
  'spent space steps drifted');
assert(eq([0, 1].map(l => tally(space
  .filter(([x]) => x === l).flatMap(d => d[4]))),
  [{ 1: 4, 2: 1, 3: 6, 4: 6, 6: 3 }, { 3: 5, 4: 1 }]),
  'per-layer space step census drifted');
// Property binding: padding carries 17 of 26
// refs; every other spender is single-step.
assert(eq(tally(space.map(([, , p]) => p)), {
  'border-inline-start': 2, 'box-shadow': 1, gap: 3, margin: 1,
  'margin-top': 1, padding: 11, 'scroll-padding-block': 1,
}), 'space property declaration census drifted');
assert(eq(tally(space.flatMap(([, , p, , ss]) => ss.map(() => p))), {
  'border-inline-start': 2, 'box-shadow': 1, gap: 3, margin: 1,
  'margin-top': 1, padding: 17, 'scroll-padding-block': 1,
}), 'space property reference census drifted');
const propsOfStep = step => [...new Set(space
  .filter(d => d[4].includes(step)).map(([, , p]) => p))].sort();
assert(eq([1, 2, 3, 4, 6].map(propsOfStep), [
  ['border-inline-start', 'box-shadow', 'padding'],
  ['margin-top'],
  ['gap', 'margin', 'padding'],
  ['gap', 'padding', 'scroll-padding-block'],
  ['padding'],
]), 'space step property binding drifted');
// Sequence morphology: the exact step tuples.
// 15 declarations spend one step; the 5 multi-
// step ones are all padding, never descending.
assert(eq(tally(space.map(d => d[4].join('-'))), {
  1: 4, 2: 1, 3: 7, '3-4': 3, '3-6': 1, 4: 3, '4-6-6': 1,
}), 'space step tuple census drifted');
const multi = space.filter(d => d[4].length > 1);
assert(multi.length === 5 &&
  multi.every(([, , p]) => p === 'padding'),
  'multi-step space declarations must stay padding');
assert(eq(tally(multi.flatMap(d =>
  d[4].slice(1).map((s, i) => d[4][i] + '>' + s))),
  { '3>4': 3, '3>6': 1, '4>6': 1, '6>6': 1 }),
  'space step transition census drifted');
for (const [, , , , ss] of multi) {
  assert(ss.every((s, i) => i === 0 || s >= ss[i - 1]),
    'space sequence descends: ' + ss);
}
// Axis roles: two-value padding is block 3 with
// a larger inline step; the sole three-value
// padding lifts inline and bottom together;
// no four-value padding may enter.
const pads = space.filter(([, , p]) => p === 'padding');
assert(eq(tally(pads.map(d => d[4].join('-'))),
  { 1: 1, 3: 4, '3-4': 3, '3-6': 1, 4: 1, '4-6-6': 1 }),
  'padding step tuple census drifted');
assert(pads.filter(d => d[4].length === 2)
  .every(d => d[4][0] === 3 && d[4][1] > d[4][0]),
  'two-value padding must stay block-tight, inline-loose');
assert(!pads.some(d => d[4].length === 4),
  'four-value padding entered the proof piece');
// Step 6 never leads a sequence and never
// leaves base padding; narrow caps at step 4
// and spends only padding/gap, so reflow
// tightens the rhythm instead of repainting it.
assert(space.every(d => d[4][0] !== 6) &&
  space.filter(d => d[4].includes(6))
    .every(([l, , p]) => l === 0 && p === 'padding'),
  'step 6 escaped base padding');
const narrow = space.filter(([l]) => l === 1);
assert(Math.max(...narrow.flatMap(d => d[4])) === 4 &&
  eq([...new Set(narrow.map(([, , p]) => p))].sort(),
    ['gap', 'padding']),
  'narrow space spend drifted');
// Companions inside space declarations: zeros
// and rail paint only, no raw length may ride
// along with a step.
const comps = value => {
  const out = [];
  let depth = 0, cur = '';
  for (const ch of value) {
    if (ch === '(') depth += 1;
    if (ch === ')') depth -= 1;
    if (ch === ' ' && depth === 0) { out.push(cur); cur = ''; }
    else cur += ch;
  }
  if (cur) out.push(cur);
  return out;
};
assert(eq(tally(space.map(([, , , v]) => comps(v).length)),
  { 1: 11, 2: 4, 3: 4, 5: 1 }),
  'space declaration component census drifted');
assert(eq(tally(space.flatMap(([, , , v]) => comps(v)
  .filter(c => !c.includes('--tc-space-')))), {
  0: 4, inset: 1, solid: 2, 'var(--tc-accent)': 1,
  'var(--tc-order-accent)': 1, 'var(--tc-owner-accent)': 1,
}), 'space companion component census drifted');
assert(eq(tally(space.map(([, s]) => s)), {
  '#log': 3, '.card': 2, '.card h3': 1, '.item, .tc-order-card': 1,
  '.m': 2, '.m .tc-msg__body': 1, '.room': 1, '.room.on': 1,
  '.tc-msg--order': 1, '.tc-msg--owner': 1, header: 2, main: 4,
}), 'space selector census drifted');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design60-ok');
