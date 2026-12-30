'use strict';
/* PAGE proof token-name morphology guard
   (design-59, leader permission #3134, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 58 (property names), 57 (class
   names), 42 (token families), 43 (token layer
   spend), 25 (token closure) and 56 (embedded
   identifiers, var names excluded): none
   classify token NAMES by hyphen-segment
   structure. 75 var(--tc-*) references over 26
   tokens split 2/3/4 segments; the sole
   4-segment family is tc-font-size-*, and a
   numeric tail belongs only to the tc-space-*
   scale, so a rename flattening a type token
   or numbering a paint token would silently
   break the naming contract while family and
   closure counts stay green.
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
// References as [layer, name without the --
// prefix], source order. Every var() in the
// piece is a bare --tc-* reference: no
// fallback, no whitespace, no foreign token.
assert((bare.match(/var\(/g) || []).length === 75,
  'proof var() census drifted');
const refs = [];
layers.forEach(([, body], layer) => {
  for (const m of body.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
    refs.push([layer, m[1].slice(2)]);
  }
});
assert(refs.length === 75, 'proof token-reference census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  refs.filter(([x]) => x === l).length), [67, 7, 1, 0, 0]),
  'per-layer token-reference census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  new Set(refs.filter(([x]) => x === l).map(([, n]) => n)).size),
  [26, 3, 1, 0, 0]), 'per-layer distinct token census drifted');
// Conditional layers spend almost no tokens:
// narrow reuses two space steps and one type
// step, contrast re-inks with tc-text alone,
// reduced-motion and forced-colors spend none.
assert(eq(refs.filter(([l]) => l > 0).map(([, n]) => n).sort(),
  ['tc-font-size-md', 'tc-space-3', 'tc-space-3', 'tc-space-3',
   'tc-space-3', 'tc-space-3', 'tc-space-4', 'tc-text']),
  'conditional-layer token spend drifted');
const names = refs.map(([, n]) => n);
const distinct = [...new Set(names)].sort();
assert(distinct.length === 26, 'distinct token census drifted');
const tally = list => {
  const c = {};
  for (const n of list) c[n] = (c[n] || 0) + 1;
  return Object.fromEntries(Object.entries(c).sort());
};
// Segment morphology; no other depth may enter.
const segs = n => n.split('-');
assert(eq([2, 3, 4].map(k =>
  names.filter(n => segs(n).length === k).length), [16, 49, 10]),
  'token segment reference census drifted');
assert(eq([2, 3, 4].map(k =>
  distinct.filter(n => segs(n).length === k).length), [5, 17, 4]),
  'token segment distinct census drifted');
assert(eq([2, 3, 4].map(k => [0, 1, 2, 3, 4].map(l =>
  refs.filter(([x, n]) => x === l && segs(n).length === k).length)),
  [[15, 0, 1, 0, 0], [43, 6, 0, 0, 0], [9, 1, 0, 0, 0]]),
  'per-layer token segment census drifted');
assert(eq([2, 4].map(k => distinct.filter(n => segs(n).length === k)), [
  ['tc-accent', 'tc-bg', 'tc-border', 'tc-surface', 'tc-text'],
  ['tc-font-size-lg', 'tc-font-size-md',
   'tc-font-size-sm', 'tc-font-size-xl'],
]), 'token segment name sets drifted');
// Family root (second segment): space and font
// carry the deep names; 10 of 15 roots stand
// singleton, so a new family cannot slip in as
// a rename of an existing token.
assert(eq(tally(names.map(n => segs(n)[1])), {
  accent: 2, bg: 1, border: 5, focus: 1, font: 11, motion: 3,
  order: 2, owner: 1, radius: 4, shadow: 3, sidebar: 1,
  space: 26, surface: 6, tap: 1, text: 8,
}), 'token root incidence drifted');
assert(eq(tally(distinct.map(n => segs(n)[1])), {
  accent: 1, bg: 1, border: 1, focus: 1, font: 5, motion: 1,
  order: 1, owner: 1, radius: 2, shadow: 1, sidebar: 1,
  space: 5, surface: 2, tap: 1, text: 2,
}), 'token root distinct census drifted');
const roots = [...new Set(distinct.map(n => segs(n)[1]))];
assert(roots.length === 15 &&
  roots.filter(r => distinct.filter(n =>
    segs(n)[1] === r).length === 1).length === 10,
  'singleton token root census drifted');
// Last segment: the space step 3 is the busiest
// tail; every numeric tail is a space step and
// no digit hides in any other segment.
assert(eq(tally(names.map(n => segs(n).at(-1))), {
  1: 4, 2: 1, 3: 11, 4: 7, 6: 3, accent: 5, badge: 3,
  bg: 1, border: 5, card: 3, lg: 4, md: 5, min: 1,
  muted: 3, raised: 3, ring: 1, sans: 1, sm: 4,
  surface: 3, text: 5, w: 1, xl: 1,
}), 'token tail incidence drifted');
assert(eq(distinct.filter(n => /[0-9]/.test(n)),
  ['tc-space-1', 'tc-space-2', 'tc-space-3',
   'tc-space-4', 'tc-space-6']),
  'numeric token names drifted');
assert(names.filter(n => /^[0-9]$/.test(segs(n).at(-1))).length === 26,
  'numeric-tail reference census drifted');
// Name discipline: tc- prefix, lowercase hyphen
// grammar, one-letter segments only as the
// sidebar width and the space steps.
for (const name of distinct) {
  assert(/^tc-[a-z]+(-([a-z]+|[0-9]))*$/.test(name),
    'token name left morphology grammar: ' + name);
}
assert(eq(distinct.filter(n =>
  segs(n).some(s => s.length === 1)),
  ['tc-sidebar-w', 'tc-space-1', 'tc-space-2',
   'tc-space-3', 'tc-space-4', 'tc-space-6']),
  'one-letter token segment names drifted');
assert(names.reduce((sum, n) =>
  sum + (n.match(/-/g) || []).length, 0) === 144 &&
  distinct.reduce((sum, n) =>
    sum + (n.match(/-/g) || []).length, 0) === 51,
  'token hyphen census drifted');
assert(eq(distinct.map(n => n.length + 2).sort((a, b) => a - b),
  [7, 9, 11, 11, 12, 12, 12, 12, 12, 12, 12, 14, 14, 14, 14,
   15, 15, 16, 17, 17, 17, 17, 17, 17, 17, 19]),
  'token name lengths drifted');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design59-ok');
