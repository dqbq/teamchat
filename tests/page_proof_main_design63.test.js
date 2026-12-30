'use strict';
/* PAGE proof outline morphology guard
   (design-63, leader permission 23:41,
   opinion #3361 upgrade-lab, owner #1566
   HELD): PROOF ONLY, no PAGE/staged edit, no
   live look change. Distinct from 62 (shadow
   morphology), 61 (border triples), 35
   (focus/hover affordance) and 24 (the focus
   refinement itself): none classify outline
   as one morphology. 5 of 104 declarations
   draw or repaint an outline: 2 width/style/
   paint triples, 2 offsets of opposite sign,
   1 colour-only forced repaint; narrow,
   contrast and motion layers draw none. The
   message focus ring sits OUTSIDE its card
   (+2px) while the selected-room ring sits
   INSIDE (-2px) so selection shifts no
   layout; flipping a sign, dashing the style
   or colour-only repainting a selector with
   no base outline would silently kill the
   signal while border and shadow guards stay
   green. Composer untouched. CI judge. */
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
// value], source order; outline* is the facet.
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
const out = decls.filter(([, , p]) => p.startsWith('outline'));
assert(out.length === 5, 'outline declaration census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  out.filter(([x]) => x === l).length), [2, 0, 0, 0, 3]),
  'per-layer outline census drifted: narrow, contrast ' +
  'and motion layers must draw no outline');
assert(eq(tally(out.map(([, , p]) => p)), {
  outline: 2, 'outline-color': 1, 'outline-offset': 2,
}), 'outline property census drifted');
assert(eq(tally(out.map(([, , , v]) => comps(v).length)),
  { 1: 3, 3: 2 }), 'outline component arity drifted');
assert(eq(out.map(([l, s, p, v]) => l + '|' + s + '|' + p + '|' + v), [
  '0|.m:focus-within|outline|2px solid var(--tc-focus-ring)',
  '0|.m:focus-within|outline-offset|2px',
  '4|.room.on|outline|2px solid Highlight',
  '4|.room.on|outline-offset|-2px',
  '4|.m:focus-within|outline-color|Highlight',
]), 'outline selector/property/value binding drifted');
// The triple: width, style, paint in that
// order, 2px solid without exception -- no
// dashed/dotted/double, no width/style
// longhand, and no outline ever suppressed.
const triple = out.filter(([, , p]) => p === 'outline');
assert(triple.every(([, , , v]) =>
  comps(v)[0] === '2px' && comps(v)[1] === 'solid'),
  'outline triples must stay 2px/solid/paint');
assert(eq(tally(triple.map(([, , , v]) => comps(v)[2])),
  { Highlight: 1, 'var(--tc-focus-ring)': 1 }),
  'outline paint census drifted');
assert(!out.some(([, , p]) =>
  p === 'outline-width' || p === 'outline-style'),
  'outline width/style longhand entered');
assert(!out.some(([, , , v]) => /^(none|0)\b/.test(v)),
  'outline must never be suppressed');
// Offset sign pairing: every triple carries
// an offset on the same selector in the same
// layer, magnitudes equal, signs opposite --
// focus ring outside the card, selected-room
// ring inside its frame, shifting no layout.
const offsets = out.filter(([, , p]) => p === 'outline-offset');
assert(eq(offsets.map(([l, s]) => l + '|' + s),
  triple.map(([l, s]) => l + '|' + s)),
  'every outline triple must pair with its offset');
assert(eq(tally(offsets.map(([, , , v]) => v)),
  { '-2px': 1, '2px': 1 }), 'outline offset census drifted');
assert(offsets[0][3] === '2px' && offsets[1][3] === '-2px' &&
  Math.abs(parseInt(offsets[0][3], 10)) ===
  Math.abs(parseInt(offsets[1][3], 10)),
  'focus offset must stay +2px, selected-room -2px');
// Forced asymmetry: .room.on has no base
// outline, so forced colours must give it a
// full triple (a colour-only repaint would
// render nothing); .m:focus-within already
// has the base triple, so forced colours
// repaint its colour alone. The room outline
// arrives exactly where its inset shadow is
// removed, so the selected signal survives.
const baseSel = triple.filter(([l]) => l === 0).map(([, s]) => s);
assert(eq(baseSel, ['.m:focus-within']),
  'base outline must belong to message focus alone');
assert(!baseSel.includes('.room.on') &&
  triple.some(([l, s]) => l === 4 && s === '.room.on'),
  'forced room outline must stay a full triple');
assert(out.some(([l, s, p, v]) => l === 4 &&
  s === '.m:focus-within' && p === 'outline-color' &&
  v === 'Highlight'),
  'forced focus outline must repaint colour only');
assert(decls.some(([l, s, p, v]) => l === 4 && s === '.room.on' &&
  p === 'box-shadow' && v === 'none'),
  'forced room outline must replace the removed shadow');
// Outlines mark state only, never rest: every
// outline selector is a focus or selected
// state, and the proof adds no :focus-visible
// ring of its own beside the PAGE global one.
assert(out.every(([, s]) => /(:focus-within|\.on)$/.test(s)),
  'outline escaped its state selectors');
assert(!bare.includes(':focus-visible'),
  'proof must not fork the global focus-visible ring');
assert(eq(tally(out.map(([, s]) => s)),
  { '.m:focus-within': 3, '.room.on': 2 }),
  'outline selector census drifted');
// Every outline selector also carries a
// border* edge in the base layer (message
// frame, selected-room repaint): the outline
// supplements the frame, never replaces it.
for (const s of ['.m:focus-within', '.room.on']) {
  const host = s.replace(':focus-within', '');
  assert(decls.some(([l, x, p]) =>
    l === 0 && x === host && p.startsWith('border')),
    'outline host lost its border edge: ' + s);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design63-ok');
