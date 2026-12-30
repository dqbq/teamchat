'use strict';
/* PAGE proof BEM class-name morphology guard
   (design-57, leader 21:45, opinion upgrade-lab,
   owner #1566 HELD): PROOF ONLY, no PAGE/staged
   edit, no live look change. Distinct from 56
   (embedded identifiers), 48 (list grouping), 44
   (selector incidence) and 39 (selector census/
   specificity -- combinators judged there): none
   classify class-name STRUCTURE. 42 tokens over
   14 names split plain/tc-block/__element/
   --modifier; a rename breaking the BEM join
   disconnects the proof rule from its markup
   while declaration censuses stay green.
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
const decls = [];
const sels = [];
layers.forEach(([, body], layer) => {
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)}/g)) {
    const list = rule[1].trim().replace(/\s+/g, ' ');
    for (const sel of list.split(',')) sels.push([layer, sel.trim()]);
    for (const part of rule[2].split(';')) {
      if (part.includes(':')) decls.push(part.trim());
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
// Class tokens [layer, selector, name], source order.
const classes = [];
for (const [layer, sel] of sels) {
  for (const m of sel.matchAll(/\.([A-Za-z0-9_-]+)/g)) {
    classes.push([layer, sel, m[1]]);
  }
}
assert(classes.length === 42, 'class-token census drifted');
const distinct = [...new Set(classes.map(x => x[2]))].sort();
assert(distinct.length === 14, 'distinct class census drifted');
const tally = names => {
  const c = {};
  for (const n of names) c[n] = (c[n] || 0) + 1;
  return Object.fromEntries(Object.entries(c).sort());
};
assert(eq(tally(classes.map(x => x[2])), {
  card: 6, item: 2, m: 8, on: 2, room: 5,
  'tc-app-header__sub': 2, 'tc-app-header__title': 1,
  'tc-msg--order': 2, 'tc-msg--owner': 4, 'tc-msg__agent': 1,
  'tc-msg__body': 3, 'tc-msg__id': 2, 'tc-order-card': 3,
  'tc-room-header__title': 1,
}), 'class-token incidence drifted');
// Morphology forms; no other form may enter unseen.
const form = name => name.includes('__') ? 'element'
  : name.includes('--') ? 'modifier'
  : name.startsWith('tc-') ? 'tc-block' : 'plain';
const FORMS = ['plain', 'tc-block', 'element', 'modifier'];
assert(eq(FORMS.map(f =>
  classes.filter(x => form(x[2]) === f).length), [23, 3, 10, 6]),
  'class morphology token census drifted');
assert(eq(FORMS.map(f =>
  distinct.filter(n => form(n) === f).length), [5, 1, 6, 2]),
  'class morphology distinct census drifted');
assert(eq(FORMS.map(f => [0, 1, 2, 3, 4].map(l =>
  classes.filter(x => form(x[2]) === f && x[0] === l).length)),
  [[12, 2, 1, 2, 6], [2, 0, 0, 0, 1],
   [7, 1, 2, 0, 0], [3, 1, 0, 0, 2]]),
  'per-layer morphology census drifted');
assert(eq(FORMS.map(f => distinct.filter(n => form(n) === f)), [
  ['card', 'item', 'm', 'on', 'room'],
  ['tc-order-card'],
  ['tc-app-header__sub', 'tc-app-header__title', 'tc-msg__agent',
   'tc-msg__body', 'tc-msg__id', 'tc-room-header__title'],
  ['tc-msg--order', 'tc-msg--owner'],
]), 'class morphology name sets drifted');
// Three blocks own elements, tc-msg alone owns
// both modifiers, no base stands as bare block.
const elements = classes.filter(x => form(x[2]) === 'element');
assert(eq(tally(elements.map(x => x[2].split('__')[0])),
  { 'tc-app-header': 3, 'tc-msg': 6, 'tc-room-header': 1 }) &&
  eq(tally(elements.map(x => x[2].split('__')[1])),
  { agent: 1, body: 3, id: 2, sub: 2, title: 2 }),
  'element block/name incidence drifted');
// __title alone is shared by two blocks.
assert(eq([...new Set(elements.filter(x =>
  x[2].endsWith('__title')).map(x => x[2].split('__')[0]))].sort(),
  ['tc-app-header', 'tc-room-header']),
  'shared __title ownership drifted');
const modifiers = classes.filter(x => form(x[2]) === 'modifier');
assert(eq(tally(modifiers.map(x => x[2].split('--')[0])),
  { 'tc-msg': 6 }) &&
  eq(tally(modifiers.map(x => x[2].split('--')[1])),
  { order: 2, owner: 4 }),
  'modifier base/name incidence drifted');
assert(eq(modifiers.map(x => [x[0], x[1]]), [
  [0, '.tc-msg--owner'], [0, '.tc-msg--owner .tc-msg__body'],
  [0, '.tc-msg--order'], [1, '.tc-msg--owner .tc-msg__body'],
  [4, '.tc-msg--owner'], [4, '.tc-msg--order'],
]), 'modifier sites drifted');
for (const base of ['tc-msg', 'tc-app-header', 'tc-room-header']) {
  assert(!distinct.includes(base),
    'BEM base gained a bare block rule: ' + base);
}
// Compounds: 9 class-free, 38 single-class, one
// multi-class join (.room.on); on never alone.
const compounds = sels.flatMap(([layer, sel]) =>
  sel.split(' ').map(comp => [layer, sel, comp]));
assert(compounds.length === 49, 'compound census drifted');
assert(eq([0, 1, 2].map(n => compounds.filter(([, , c]) =>
  (c.match(/\./g) || []).length === n).length), [9, 38, 2]),
  'classes-per-compound census drifted');
assert(eq(compounds.filter(([, , c]) =>
  (c.match(/\./g) || []).length === 2).map(x => [x[0], x[2]]),
  [[0, '.room.on'], [4, '.room.on']]),
  'multi-class compound drifted');
assert(classes.filter(x => x[2] === 'on')
  .every(x => x[1] === '.room.on'),
  'state class on detached from .room host');
// Scoping: 32 lone, 6 hosts, 4 scoped targets
// (always __element, never a plain name).
const scoped = classes.filter(x => x[1].includes(' '));
assert(scoped.length === 10, 'descendant-scoped token census drifted');
assert(eq(tally(scoped.filter(x =>
  x[1].split(' ')[0].includes('.' + x[2])).map(x => x[2])),
  { card: 3, m: 1, 'tc-msg--owner': 2 }),
  'scoping-host incidence drifted');
assert(eq(scoped.filter(x =>
  !x[1].split(' ')[0].includes('.' + x[2])).map(x => [x[0], x[2]]), [
  [0, 'tc-room-header__title'], [0, 'tc-msg__body'],
  [0, 'tc-msg__body'], [1, 'tc-msg__body'],
]), 'scoped element targets drifted');
// Name discipline: plain single words, tc- names
// hyphen-joined, underscores only in __ joins.
for (const name of distinct) {
  assert(/^[a-z][a-z-]*(__[a-z]+|--[a-z]+)?$/.test(name),
    'class name left morphology grammar: ' + name);
  assert(!(name.includes('__') && name.includes('--')),
    'modifier hung on an element: ' + name);
  assert(!name.replace(/__/g, '').includes('_'),
    'single underscore in class name: ' + name);
}
assert(eq(distinct.filter(n => form(n) === 'plain')
  .map(n => n.length).sort((a, b) => a - b), [1, 2, 4, 4, 4]),
  'plain class name lengths drifted');
assert(classes.reduce((sum, x) =>
  sum + (x[2].match(/_/g) || []).length, 0) === 20,
  'underscore census drifted');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design57-ok');
