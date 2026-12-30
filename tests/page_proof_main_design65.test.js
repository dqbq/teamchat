'use strict';
/* PAGE proof sizing/measure morphology guard
   (design-65, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 64 (transition), 63 (outline),
   27 (layout breadth pins), 30 (reflow) and 54
   (literal units): none classify box sizing as
   one morphology. Only 5 of 104 declarations
   size a box, and every one is a cap or a
   floor, never a fixed size: 4 max-width caps
   (shell 1440px, message measure min(72ch,
   94%), owner and narrow message 100%) and 1
   min-height floor (room tap target token).
   No width, height, min-width, max-height,
   logical size, aspect-ratio or box-sizing
   anywhere, so content drives block size and
   the grid drives inline size; a fixed height
   or width slipped in would clip owner text
   or break the narrow reflow while the border,
   shadow and transition guards stay green.
   line-height is typography, not sizing, and
   the narrow breakpoint's max-width feature is
   a media condition, not a declaration.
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
// value], source order; box sizing is the facet.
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
const sizing = decls.filter(([, , p]) =>
  /^(min-|max-)?(width|height)$/.test(p) ||
  /^(min-|max-)?(inline|block)-size$/.test(p) ||
  p === 'aspect-ratio' || p === 'box-sizing');
assert(sizing.length === 5, 'sizing declaration census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  sizing.filter(([x]) => x === l).length), [4, 1, 0, 0, 0]),
  'per-layer sizing census drifted: contrast, motion ' +
  'and forced layers must resize nothing');
assert(eq(sizing.map(([l, s, p, v]) => l + '|' + s + '|' + p + '|' + v), [
  '0|main|max-width|1440px',
  '0|.room|min-height|var(--tc-tap-min)',
  '0|.m|max-width|min(72ch, 94%)',
  '0|.tc-msg--owner|max-width|100%',
  '1|.m|max-width|100%',
]), 'sizing selector/property/value binding drifted');
// Caps and one floor only: no fixed size may
// enter, in physical or logical spelling.
assert(eq(tally(sizing.map(([, , p]) => p)),
  { 'max-width': 4, 'min-height': 1 }),
  'sizing property census drifted');
for (const fixed of ['width', 'height', 'min-width', 'max-height',
    'inline-size', 'block-size', 'min-inline-size',
    'max-inline-size', 'min-block-size', 'max-block-size',
    'aspect-ratio', 'box-sizing']) {
  assert(!decls.some(([, , p]) => p === fixed),
    'fixed sizing entered the proof: ' + fixed);
}
// Value morphology: the shell cap is the sole
// px size, the message measure the sole ch and
// sole function, 100% the sole repeated cap,
// and the tap floor the sole token spend.
assert(eq(tally(sizing.map(([, , , v]) => v)), {
  '100%': 2, '1440px': 1,
  'min(72ch, 94%)': 1, 'var(--tc-tap-min)': 1,
}), 'sizing value census drifted');
assert(eq(sizing.filter(([, , , v]) => v.includes('px'))
  .map(([, s]) => s), ['main']),
  'only the shell cap may spend px');
assert(eq(sizing.filter(([, , , v]) => v.includes('ch'))
  .map(([, s]) => s), ['.m']),
  'only the message measure may spend ch');
assert(eq(sizing.filter(([, , , v]) => v.includes('%'))
  .map(([, s]) => s), ['.m', '.tc-msg--owner', '.m']),
  'percent caps must stay message and owner alone');
assert(eq(sizing.filter(([, , , v]) => v.startsWith('var('))
  .map(([, , p]) => p), ['min-height']),
  'only the tap floor may spend a sizing token');
assert(!sizing.some(([, , , v]) => /calc\(|clamp\(|max\(/.test(v)),
  'sizing must not grow calc/clamp/max arithmetic');
// Pairings: owner cap rides align-self stretch
// (sovereign full width, never colour alone),
// the shell cap rides the grid it bounds, the
// room floor rides its padding with no height
// to clip it, and the narrow layer lifts the
// message measure to the owner cap exactly.
for (const [l, s, p, v] of [
    [0, '.tc-msg--owner', 'align-self', 'stretch'],
    [0, 'main', 'grid-template-columns',
      'var(--tc-sidebar-w) minmax(0, 1fr) 300px'],
    [0, '.room', 'padding', 'var(--tc-space-3)']]) {
  assert(decls.some(([x, y, q, w]) =>
    x === l && y === s && q === p && w === v),
    'sizing pairing lost: ' + s + ' ' + p);
}
const msgCaps = sizing.filter(([, s, p]) =>
  s === '.m' && p === 'max-width').map(([, , , v]) => v);
assert(eq(msgCaps, ['min(72ch, 94%)', '100%']),
  'narrow layer must lift the message measure to full width');
assert(layers[1][0].includes('(max-width: 900px)'),
  'narrow breakpoint feature drifted');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design65-ok');
