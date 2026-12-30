'use strict';
/* PAGE proof shadow/elevation morphology
   guard (design-62, leader permission #3311,
   opinion #3323 upgrade-lab, owner #1566
   HELD): PROOF ONLY, no PAGE/staged edit, no
   live look change. Distinct from 61 (border
   triples), 60 (spacing sequences), 59 (token
   names), 52 (shorthand arity/reset) and 33
   (flat surfaces): none classify box-shadow
   arity, paint pairing and forced removal as
   one morphology. 6 of 104 declarations cast
   or remove shadow: 3 token card shadows, 1
   inset selected-room signal, 2 forced none
   removals; narrow, contrast and motion
   layers cast nothing. A blur, a shadow on
   the calm message/item surfaces, or forced
   colours keeping elevation would redraw the
   hierarchy while border and spacing guards
   stay green. Composer untouched. CI judge. */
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
// value], source order; box-shadow is facet.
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
const shadow = decls.filter(([, , p]) => p === 'box-shadow');
assert(shadow.length === 6, 'box-shadow census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  shadow.filter(([x]) => x === l).length), [4, 0, 0, 0, 2]),
  'per-layer shadow census drifted: narrow, contrast ' +
  'and motion layers must cast no shadow');
assert(!decls.some(([, , p]) =>
  p.includes('shadow') && p !== 'box-shadow'),
  'text-shadow or shadow longhand entered');
assert(!decls.some(([, , p]) => p === 'filter') &&
  !/drop-shadow\(/.test(staged),
  'filter drop-shadow entered beside box-shadow');
assert(eq(tally(shadow.map(([, , , v]) => v)), {
  'inset var(--tc-space-1) 0 0 var(--tc-accent)': 1,
  none: 2, 'var(--tc-shadow-card)': 3,
}), 'box-shadow value census drifted');
assert(eq(tally(shadow.map(([, , , v]) => comps(v).length)),
  { 1: 5, 5: 1 }), 'box-shadow component arity drifted');
// Base elevation in source order: token card
// shadow on header, card and owner only --
// the calm .m and .item surfaces cast none,
// so elevation marks sovereignty, not every
// framed box. The one inset is the selected
// room signal, blur 0 and no spread, its
// space-1 offset matching the owner rail.
const base = shadow.filter(([l]) => l === 0);
assert(eq(base.map(([, s, , v]) => s + '|' + v), [
  'header|var(--tc-shadow-card)',
  '.card|var(--tc-shadow-card)',
  '.room.on|inset var(--tc-space-1) 0 0 var(--tc-accent)',
  '.tc-msg--owner|var(--tc-shadow-card)',
]), 'base shadow selector/value binding drifted');
const inset = base.filter(([, , , v]) => v.startsWith('inset '));
assert(inset.length === 1 &&
  eq(comps(inset[0][3]),
    ['inset', 'var(--tc-space-1)', '0', '0', 'var(--tc-accent)']),
  'inset signal must stay space-1/0/0 accent, no spread');
// Paint pairing: token shadow sits only on
// surface paint, the inset signal only on
// surface-raised, so elevation never floats
// over the raised calm layer it must outrank.
const paint = {};
for (const [l, s, p, v] of decls) {
  if (l === 0 && p === 'background') paint[s] = v;
}
assert(eq(base.map(([, s]) => s + '=' + paint[s]), [
  'header=var(--tc-surface)', '.card=var(--tc-surface)',
  '.room.on=var(--tc-surface-raised)',
  '.tc-msg--owner=var(--tc-surface)',
]), 'shadow/background paint pairing drifted');
// Every base shadow selector also carries a
// border* edge in the base layer (header
// rule, card frame, room repaint, owner
// rail): elevation never stands alone.
for (const [, s] of base) {
  assert(decls.some(([l, x, p]) =>
    l === 0 && x === s && p.startsWith('border')),
    'shadow selector lost its border edge: ' + s);
}
// Forced colours remove elevation outright,
// grouped frames first, selected room next;
// no token or inset shadow survives there.
const forced = shadow.filter(([l]) => l === 4);
assert(eq(forced.map(([, s, , v]) => s + '|' + v), [
  'header, .card, .m, .item, .tc-order-card|none',
  '.room.on|none',
]), 'forced-colors must remove shadow with none only');
assert(eq(tally(shadow.map(([, s]) => s)), {
  '.card': 1, '.room.on': 2, '.tc-msg--owner': 1,
  header: 1, 'header, .card, .m, .item, .tc-order-card': 1,
}), 'box-shadow selector census drifted');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design62-ok');
