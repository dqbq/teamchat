'use strict';
/* PAGE proof property-name morphology guard
   (design-58, leader rotation 22:03, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 57 (class-name structure), 52
   (shorthand reset), 51 (inheritance), 45
   (property layer-incidence) and 37 (property
   vocabulary): none classify property NAMES by
   hyphen-segment structure. 104 declarations
   over 32 properties split 1/2/3/4 segments;
   the sole 4-segment name is the logical rail
   colour forced-colors repaints, so a rename
   to a physical or shorter form would silently
   drop the rail while vocabulary counts and
   declaration censuses stay green.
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
// Declarations as [layer, property], source order.
const decls = [];
const sels = [];
layers.forEach(([, body], layer) => {
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)}/g)) {
    const list = rule[1].trim().replace(/\s+/g, ' ');
    for (const sel of list.split(',')) sels.push([layer, sel.trim()]);
    for (const part of rule[2].split(';')) {
      if (part.includes(':')) {
        decls.push([layer, part.split(':')[0].trim()]);
      }
    }
  }
});
assert(decls.length === 104, 'proof declaration count drifted');
assert((bare.match(/var\(--tc-/g) || []).length === 75,
  'proof token-reference census drifted');
assert(sels.length === 43 &&
  new Set(sels.map(([, s]) => s)).size === 23,
  'proof selector census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  sels.filter(([x]) => x === l).length), [24, 5, 3, 2, 9]),
  'per-layer selector census drifted');
const props = decls.map(([, p]) => p);
const distinct = [...new Set(props)].sort();
assert(distinct.length === 32, 'distinct property census drifted');
const tally = names => {
  const c = {};
  for (const n of names) c[n] = (c[n] || 0) + 1;
  return Object.fromEntries(Object.entries(c).sort());
};
// Segment morphology; no other depth may enter.
const segs = p => p.split('-').length;
assert(eq([1, 2, 3, 4].map(n =>
  props.filter(p => segs(p) === n).length), [42, 53, 7, 2]),
  'property segment token census drifted');
assert(eq([1, 2, 3, 4].map(n =>
  distinct.filter(p => segs(p) === n).length), [10, 17, 4, 1]),
  'property segment distinct census drifted');
assert(eq([1, 2, 3, 4].map(n => [0, 1, 2, 3, 4].map(l =>
  decls.filter(([x, p]) => x === l && segs(p) === n).length)),
  [[34, 5, 1, 1, 1], [46, 2, 0, 0, 5],
   [6, 1, 0, 0, 0], [0, 0, 0, 0, 2]]),
  'per-layer segment census drifted');
assert(eq([1, 3, 4].map(n => distinct.filter(p => segs(p) === n)), [
  ['background', 'border', 'color', 'gap', 'margin', 'outline',
   'padding', 'position', 'top', 'transition'],
  ['border-inline-start', 'font-variant-numeric',
   'grid-template-columns', 'scroll-padding-block'],
  ['border-inline-start-color'],
]), 'segment name sets drifted');
// First-segment families: border and font alone
// carry the deep names; 17 roots stand singleton.
assert(eq(tally(props.map(p => p.split('-')[0])), {
  align: 1, background: 7, border: 17, box: 6, color: 8,
  font: 17, gap: 3, grid: 2, letter: 5, line: 5, margin: 3,
  max: 4, min: 1, outline: 5, padding: 11, position: 1,
  scroll: 1, text: 2, top: 1, transition: 3, z: 1,
}), 'property root incidence drifted');
assert(eq(tally(distinct.map(p => p.split('-')[0])), {
  align: 1, background: 1, border: 6, box: 1, color: 1,
  font: 4, gap: 1, grid: 1, letter: 1, line: 1, margin: 2,
  max: 1, min: 1, outline: 3, padding: 1, position: 1,
  scroll: 1, text: 1, top: 1, transition: 1, z: 1,
}), 'property root distinct census drifted');
const roots = [...new Set(distinct.map(p => p.split('-')[0]))];
assert(roots.length === 21 &&
  roots.filter(r => distinct.filter(p =>
    p.split('-')[0] === r).length === 1).length === 17,
  'singleton property root census drifted');
// Last segment: -color is the busiest tail (14),
// fed by border/outline roots and bare color.
assert(eq(tally(props.map(p => p.split('-').at(-1))), {
  background: 7, block: 1, border: 4, bottom: 1, color: 14,
  columns: 2, family: 1, gap: 3, height: 6, index: 1,
  margin: 2, numeric: 1, offset: 2, outline: 2, padding: 11,
  position: 1, radius: 4, self: 1, shadow: 6, size: 10,
  spacing: 5, start: 3, top: 2, transform: 2, transition: 3,
  weight: 5, width: 4,
}), 'property tail incidence drifted');
// Direction segments: logical inline/start and
// block only; no end/left/right anywhere, and
// physical top/bottom stay two base-layer sites.
const hasSeg = (p, w) => p.split('-').includes(w);
assert(eq(['inline', 'block', 'start', 'end', 'left', 'right']
  .map(w => props.filter(p => hasSeg(p, w)).length),
  [5, 1, 5, 0, 0, 0]), 'direction segment census drifted');
assert(eq(decls.filter(([, p]) =>
  hasSeg(p, 'top') || hasSeg(p, 'bottom')),
  [[0, 'top'], [0, 'border-bottom'], [0, 'margin-top']]),
  'physical direction sites drifted');
assert(eq(decls.filter(([, p]) => segs(p) === 4),
  [[4, 'border-inline-start-color'],
   [4, 'border-inline-start-color']]),
  'sole 4-segment property left forced-colors');
// Name discipline: lowercase hyphen grammar, no
// vendor prefix, no custom property, no digit.
for (const name of distinct) {
  assert(/^[a-z]+(-[a-z]+)*$/.test(name),
    'property name left morphology grammar: ' + name);
}
assert(props.reduce((sum, p) =>
  sum + (p.match(/-/g) || []).length, 0) === 73 &&
  distinct.reduce((sum, p) =>
    sum + (p.match(/-/g) || []).length, 0) === 28,
  'property hyphen census drifted');
assert(eq(distinct.map(p => p.length).sort((a, b) => a - b),
  [3, 3, 5, 6, 6, 7, 7, 7, 8, 9, 9, 10, 10, 10, 10, 10, 10,
   11, 11, 11, 12, 13, 13, 13, 14, 14, 14, 19, 20, 20, 21, 25]),
  'property name lengths drifted');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design58-ok');
