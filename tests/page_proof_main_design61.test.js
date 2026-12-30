'use strict';
/* PAGE proof border-triple morphology guard
   (design-61, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 60 (spacing sequences), 59
   (token names), 58 (property names), 56
   (embedded identifiers), 52 (shorthand
   arity/reset) and 33 (flat surfaces): none
   classify the border WIDTH/STYLE/PAINT
   triple as one morphology. 17 of 104
   declarations are border*; 8 are triples,
   every one solid, hairline 1px for frames
   and a wider rail only at inline-start,
   while 5 colour-only repaints and 4 radii
   complete the shape. Dropping solid,
   widening a frame or repainting width in
   forced-colors would redraw every card
   while name, arity and spacing stay green.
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
// value], source order; border* is the facet.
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
const bord = decls.filter(([, , p]) => p.startsWith('border'));
assert(bord.length === 17, 'border declaration census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  bord.filter(([x]) => x === l).length), [14, 0, 0, 0, 3]),
  'per-layer border census drifted: narrow, contrast ' +
  'and motion layers must not redraw borders');
assert(eq(tally(bord.map(([, , p]) => p)), {
  border: 4, 'border-bottom': 1, 'border-color': 3,
  'border-inline-start': 3, 'border-inline-start-color': 2,
  'border-radius': 4,
}), 'border property census drifted');
assert(eq(tally(bord.map(([, , , v]) => comps(v).length)),
  { 1: 9, 3: 8 }), 'border component arity drifted');
// The triple: width, style, paint in that
// order, style solid without exception -- no
// dashed/dotted/double/none, no width/style
// longhand, no physical top/right/left edge.
const triple = bord.filter(([, , p]) =>
  ['border', 'border-bottom', 'border-inline-start'].includes(p));
assert(triple.length === 8 &&
  triple.every(([, , , v]) => comps(v)[1] === 'solid'),
  'border triples must stay width/solid/paint');
assert(!bord.some(([, , p]) =>
  /^border-(width|style|top|right|left|image)/.test(p)),
  'border longhand or physical edge entered');
assert(eq(tally(triple.map(([, , , v]) => comps(v)[0])),
  { '1px': 5, '3px': 1, 'var(--tc-space-1)': 2 }),
  'border width census drifted');
assert(eq(tally(triple.map(([, , , v]) => comps(v)[2])), {
  transparent: 1, 'var(--tc-border)': 4,
  'var(--tc-order-accent)': 2, 'var(--tc-owner-accent)': 1,
}), 'border paint census drifted');
assert(eq(tally(triple.map(([, , p, v]) => p + '=' + comps(v)[0])), {
  'border-bottom=1px': 1, 'border-inline-start=3px': 1,
  'border-inline-start=var(--tc-space-1)': 2, 'border=1px': 4,
}), 'border width/property binding drifted: only the ' +
  'inline-start rail may exceed the hairline');
// Frames pair with radius, rails and the
// header rule do not: radius selectors are
// exactly the full-border selectors, lg on
// card/message, md on room/item.
const radii = bord.filter(([, , p]) => p === 'border-radius');
assert(eq(tally(radii.map(([, , , v]) => v)),
  { 'var(--tc-radius-lg)': 2, 'var(--tc-radius-md)': 2 }),
  'border radius census drifted');
assert(eq(radii.map(([, s]) => s).sort(),
  bord.filter(([, , p]) => p === 'border')
    .map(([, s]) => s).sort()),
  'radius must pair exactly with full-border frames');
assert(eq(Object.fromEntries(radii.map(([, s, , v]) => [s, v]).sort()), {
  '.card': 'var(--tc-radius-lg)', '.item, .tc-order-card':
  'var(--tc-radius-md)', '.m': 'var(--tc-radius-lg)',
  '.room': 'var(--tc-radius-md)',
}), 'radius selector binding drifted');
// Colour-only repaints: state and forced
// layers repaint paint alone, never width or
// style, so hover/selected/forced shifts no
// layout. The room frame starts transparent
// so its selected repaint is paint-only too.
const repaint = bord.filter(([, , p]) => p.endsWith('-color'));
assert(eq(tally(repaint.map(([, , , v]) => v)), {
  CanvasText: 2, Highlight: 1, 'var(--tc-accent)': 1,
  'var(--tc-border)': 1,
}), 'border repaint census drifted');
assert(eq(repaint.filter(([l]) => l === 0)
  .map(([, s, p, v]) => s + '|' + p + '|' + v),
  ['.room.on|border-color|var(--tc-border)',
   '.m:hover|border-color|var(--tc-accent)']),
  'base border repaints must stay state-only');
assert(bord.some(([, s, , v]) =>
  s === '.room' && v === '1px solid transparent'),
  'room frame must start transparent');
const forced = bord.filter(([l]) => l === 4);
assert(forced.every(([, , p]) => p.endsWith('-color')) &&
  eq(forced.map(([, s, p, v]) => s + '|' + p + '|' + v), [
    'header, .card, .m, .item, .tc-order-card|border-color|CanvasText',
    '.tc-msg--owner|border-inline-start-color|Highlight',
    '.tc-msg--order|border-inline-start-color|CanvasText',
  ]), 'forced-colors must repaint border colour only, ' +
  'owner rail Highlight against order CanvasText');
assert(eq(tally(bord.map(([, s]) => s)), {
  '.card': 2, '.item, .tc-order-card': 2, '.m': 2,
  '.m:hover': 1, '.room': 2, '.room.on': 1,
  '.tc-msg--order': 2, '.tc-msg--owner': 2,
  '.tc-order-card': 1, header: 1,
  'header, .card, .m, .item, .tc-order-card': 1,
}), 'border selector census drifted');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design61-ok');
