'use strict';
/* PAGE proof transition morphology guard
   (design-64, leader permission, opinion
   #3414 upgrade-lab, owner #1566 HELD):
   PROOF ONLY, no PAGE/staged edit, no live
   look change. Distinct from 63 (outline),
   62 (shadow), 27 (layout/motion/elevation
   breadth) and 36 (conditional layers):
   none classify transition as one
   morphology. 3 of 104 declarations move
   anything: 2 base transitions animating
   paint only (background-color, border-
   color) on the shared motion token, and 1
   reduced-motion removal naming exactly the
   animated selectors; narrow, contrast and
   forced layers animate none. Animating a
   layout property, forking the token, or
   dropping a selector from the reduced-
   motion list would silently move layout or
   ignore the motion preference while the
   outline and shadow guards stay green.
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
// value], source order; transition* is the facet.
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
const trans = decls.filter(([, , p]) => p.startsWith('transition'));
assert(trans.length === 3, 'transition declaration census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  trans.filter(([x]) => x === l).length), [2, 0, 0, 1, 0]),
  'per-layer transition census drifted: narrow, contrast ' +
  'and forced layers must animate nothing');
assert(eq(trans.map(([l, s, p, v]) => l + '|' + s + '|' + p + '|' + v), [
  '0|.room|transition|background-color var(--tc-motion-badge), ' +
    'border-color var(--tc-motion-badge)',
  '0|.m|transition|border-color var(--tc-motion-badge)',
  '3|.room, .m|transition|none',
]), 'transition selector/property/value binding drifted');
// Shorthand only: no longhand may fork the
// timing, and no keyframe animation beside it.
assert(trans.every(([, , p]) => p === 'transition'),
  'transition longhand entered');
assert(!decls.some(([, , p]) => p.startsWith('animation')),
  'proof must not add keyframe animation');
assert(!bare.includes('@keyframes'), 'proof must not define keyframes');
// Paint only: every animated property recolours
// a surface or its edge, never layout, and
// never the all shorthand that would catch
// future layout changes by accident.
const base = trans.filter(([l]) => l === 0);
const segments = base.flatMap(([, , , v]) =>
  v.split(',').map(s => s.trim()));
assert(segments.length === 3, 'animated segment census drifted');
assert(eq(tally(segments.map(s => s.split(' ')[0])),
  { 'background-color': 1, 'border-color': 2 }),
  'animated property census drifted');
assert(segments.every(s =>
  /^(background-color|border-color) var\(--tc-motion-badge\)$/.test(s)),
  'every animated property must ride the shared motion token');
assert(!segments.some(s => s.startsWith('all ')),
  'transition must never animate all properties');
// The animated selectors are the two interactive
// surfaces, and each animated property has a
// state rule that actually changes it: room
// hover/selected repaint, message hover edge.
assert(eq(base.map(([, s]) => s), ['.room', '.m']),
  'base transition must belong to room and message alone');
for (const [sel, prop] of [['.room:hover', 'background'],
    ['.room.on', 'background'], ['.room.on', 'border-color'],
    ['.m:hover', 'border-color']]) {
  assert(decls.some(([l, s, p]) => l === 0 && s === sel && p === prop),
    'animated state rule lost: ' + sel + ' ' + prop);
}
// Reduced motion removes exactly what base
// added: same selector set, value none, and
// it is the sole declaration of its layer, so
// the preference can never half-apply.
const reduced = trans.filter(([l]) => l === 3);
assert(reduced.length === 1 && reduced[0][3] === 'none',
  'reduced-motion transition must stay a single none');
assert(eq(reduced[0][1].split(',').map(s => s.trim()),
  base.map(([, s]) => s)),
  'reduced-motion selectors must match the animated selectors');
assert(decls.filter(([l]) => l === 3).length === 1,
  'reduced-motion layer must hold the removal alone');
assert(!trans.some(([l, , , v]) => l === 0 && v === 'none'),
  'base layer must not suppress its own transition');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design64-ok');
