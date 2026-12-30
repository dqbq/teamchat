'use strict';
/* PAGE proof grid-track/alignment morphology
   guard (design-66, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 65 (sizing caps/floor), 27
   (layout geometry values), 30 (reflow/RTL)
   and 60 (spacing scale): none classify the
   layout-mode declarations as one morphology.
   Only 6 of 104 declarations arrange anything:
   2 grid-template-columns track lists on main
   alone, 3 single-token gaps, and 1 align-self
   stretch on the owner message. The proof
   creates no layout mode of its own -- no
   display, flex, float, row tracks, areas,
   auto-flow, item placement or order anywhere
   -- it only retunes the PAGE grid tracks and
   gaps it inherits. A display or fixed row
   track slipped in would rebuild the shell
   under the owner while the sizing, spacing
   and transition guards stay green. Composer
   untouched. CI judge. */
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
// value], source order; layout mode is facet.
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
const tally = list => {
  const c = {};
  for (const n of list) c[n] = (c[n] || 0) + 1;
  return Object.fromEntries(Object.entries(c)
    .sort(([a], [b]) => (a < b ? -1 : 1)));
};
const grid = decls.filter(([, , p]) =>
  p.startsWith('grid-') || p.startsWith('flex') ||
  p.startsWith('align-') || p.startsWith('justify-') ||
  p.startsWith('place-') ||
  ['display', 'gap', 'row-gap', 'column-gap',
   'order', 'float', 'clear'].includes(p));
assert(grid.length === 6, 'layout-mode declaration census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  grid.filter(([x]) => x === l).length), [4, 2, 0, 0, 0]),
  'per-layer layout census drifted: contrast, motion ' +
  'and forced layers must arrange nothing');
assert(eq(grid.map(([l, s, p, v]) => l + '|' + s + '|' + p + '|' + v), [
  '0|main|grid-template-columns|' +
    'var(--tc-sidebar-w) minmax(0, 1fr) 300px',
  '0|main|gap|var(--tc-space-4)',
  '0|#log|gap|var(--tc-space-3)',
  '0|.tc-msg--owner|align-self|stretch',
  '1|main|grid-template-columns|minmax(0, 1fr)',
  '1|main|gap|var(--tc-space-3)',
]), 'layout selector/property/value binding drifted');
// Retune only: the proof declares no layout
// mode, placement or ordering of its own.
assert(eq(tally(grid.map(([, , p]) => p)),
  { 'align-self': 1, 'gap': 3, 'grid-template-columns': 2 }),
  'layout property census drifted');
for (const mode of ['display', 'flex', 'flex-direction', 'flex-wrap',
    'flex-grow', 'flex-shrink', 'flex-basis', 'order', 'float',
    'clear', 'grid-template-rows', 'grid-template-areas',
    'grid-auto-flow', 'grid-auto-rows', 'grid-auto-columns',
    'grid-column', 'grid-row', 'justify-content', 'justify-items',
    'justify-self', 'align-content', 'align-items',
    'place-content', 'place-items', 'place-self',
    'row-gap', 'column-gap']) {
  assert(!decls.some(([, , p]) => p === mode),
    'layout mode entered the proof: ' + mode);
}
// Track morphology: main is the sole track
// selector; base is token sidebar, fluid
// centre, fixed rail; narrow drops both side
// tracks and keeps the centre track verbatim.
const tracks = grid.filter(([, , p]) => p === 'grid-template-columns')
  .map(([, s, , v]) => [s, v.match(/minmax\([^)]*\)|\S+/g)]);
assert(eq(tracks.map(([s]) => s), ['main', 'main']),
  'main must stay the sole track selector');
assert(eq(tracks.map(([, t]) => t), [
  ['var(--tc-sidebar-w)', 'minmax(0, 1fr)', '300px'],
  ['minmax(0, 1fr)'],
]), 'track list morphology drifted');
const flat = tracks.flatMap(([, t]) => t);
assert(eq(tally(flat), {
  '300px': 1, 'minmax(0, 1fr)': 2, 'var(--tc-sidebar-w)': 1,
}), 'track census drifted: centre is the sole repeat');
assert(flat.filter(t => t.includes('fr'))
  .every(t => t === 'minmax(0, 1fr)'),
  'fr may live only inside the zero-floored minmax');
assert(!flat.some(t => /repeat\(|auto-fit|auto-fill|subgrid/.test(t)),
  'tracks must not grow repeat/auto/subgrid forms');
// Gap morphology: three single-token gaps, no
// two-value form; narrow main steps down to
// the log gap exactly, one spacing step.
const gaps = grid.filter(([, , p]) => p === 'gap');
assert(eq(gaps.map(([, s]) => s), ['main', '#log', 'main']),
  'gap selectors must stay main and log alone');
assert(eq(tally(gaps.map(([, , , v]) => v)),
  { 'var(--tc-space-3)': 2, 'var(--tc-space-4)': 1 }),
  'gap value census drifted');
assert(gaps.every(([, , , v]) => /^var\(--tc-space-\d\)$/.test(v)),
  'every gap must be one spacing token, never a pair');
// Pairings: the log gap retunes a column the
// proof never redeclares, and the sole
// alignment is owner stretch riding its full
// width cap, never colour alone.
assert(!decls.some(([, s, p]) => s === '#log' &&
  (p.startsWith('grid-') || p === 'display')),
  'log must keep its inherited layout mode');
assert(decls.some(([l, s, p, v]) => l === 0 &&
  s === '.tc-msg--owner' && p === 'max-width' && v === '100%'),
  'owner stretch must ride the full-width cap');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design66-ok');
