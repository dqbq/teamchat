'use strict';
/* PAGE proof-piece shorthand-reset guard (design-52,
   leader permission 20:22, opinion upgrade-lab, owner
   #1566 gate HELD): PROOF ONLY, no PAGE/staged edit.
   Distinct from design-51 (inheritance), 50 (value
   form), 49 (repeats), 48 (sharing), 37 (vocabulary):
   none classify by SHORTHAND. A shorthand resets
   unnamed subproperties to initial (bare background
   wipes image/position/repeat; border re-decides
   width/style/colour); a longhand repaints one facet,
   resets nothing -- forced-colors relies on that.
   41/104 shorthand (11 props), 7 override, 56 atomic.
   Composer untouched. CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');
for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}
const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');
const layers = [];
for (const m of bare.matchAll(/@media([^{]+)\{/g)) {
  let depth = 1;
  let j = m.index + m[0].length;
  const start = j;
  while (depth > 0) {
    if (bare[j] === '{') depth += 1;
    else if (bare[j] === '}') depth -= 1;
    j += 1;
  }
  layers.push([m[1].trim().replace(/\s+/g, ' '), bare.slice(start, j - 1)]);
}
assert(JSON.stringify(layers.map(([name]) => name)) === JSON.stringify(
  ['screen', 'screen and (max-width: 900px)', '(prefers-contrast: more)',
   '(prefers-reduced-motion: reduce)', '(forced-colors: active)']),
  'proof media layer order drifted');
const blocks = [];
layers.forEach(([, body], layer) => {
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)\}/g)) {
    const rows = [];
    for (const part of rule[2].split(';')) {
      if (!part.includes(':')) continue;
      const at = part.indexOf(':');
      rows.push([part.slice(0, at).trim(),
        part.slice(at + 1).trim().replace(/\s+/g, ' ')]);
    }
    blocks.push([layer, rule[1].trim().replace(/\s+/g, ' '), rows]);
  }
});
assert(blocks.length === 35, 'proof rule count drifted: ' + blocks.length);
const decls = blocks.flatMap(([layer, selector, rows]) =>
  rows.map(([prop, value]) => [layer, selector, prop, value]));
assert(decls.length === 104,
  'proof declaration count drifted: ' + decls.length);
// Exhaustive: shorthand, override, or atomic -- one
// side only, no uncounted reset can enter.
const SHORTHAND = {
  'background': 7, 'border': 4, 'border-bottom': 1,
  'border-inline-start': 3, 'border-radius': 4, 'gap': 3,
  'margin': 2, 'outline': 2, 'padding': 11,
  'scroll-padding-block': 1, 'transition': 3,
};
const OVERRIDE = {
  'border-color': 3, 'border-inline-start-color': 2,
  'margin-top': 1, 'outline-color': 1,
};
const ATOMIC = [
  'align-self', 'box-shadow', 'color', 'font-family', 'font-size',
  'font-variant-numeric', 'font-weight', 'grid-template-columns',
  'letter-spacing', 'line-height', 'max-width', 'min-height',
  'outline-offset', 'position', 'text-transform', 'top', 'z-index',
];
const seen = new Map();
for (const [, , prop] of decls) seen.set(prop, (seen.get(prop) || 0) + 1);
assert(seen.size === 32, 'proof property vocabulary drifted: ' + seen.size);
for (const [prop, count] of Object.entries(SHORTHAND)) {
  assert(seen.get(prop) === count, 'proof shorthand ' + prop + ' drifted');
}
for (const [prop, count] of Object.entries(OVERRIDE)) {
  assert(seen.get(prop) === count, 'proof override ' + prop + ' drifted');
}
assert(JSON.stringify([...seen.keys()]
  .filter(prop => !(prop in SHORTHAND) && !(prop in OVERRIDE)).sort()) ===
  JSON.stringify(ATOMIC), 'proof atomic property set drifted');
const shorthand = decls.filter(([, , prop]) => prop in SHORTHAND);
const override = decls.filter(([, , prop]) => prop in OVERRIDE);
assert(shorthand.length === 41 && override.length === 7 &&
  decls.length - shorthand.length - override.length === 56,
  'proof shorthand/override/atomic split drifted');
// Per layer: base 34/41 resets; narrow box-only;
// contrast none; reduced transition-off; forced outline.
assert(JSON.stringify([0, 1, 2, 3, 4].map(layer => [
  shorthand.filter(([at]) => at === layer).length,
  decls.filter(([at]) => at === layer).length,
])) === JSON.stringify([[34, 86], [5, 8], [0, 1], [1, 1], [1, 8]]),
  'proof per-layer shorthand census drifted');
assert(blocks.filter(([, , rows]) =>
  rows.some(([prop]) => prop in SHORTHAND)).length === 22,
  'proof shorthand-carrying block count drifted');
// Seven override sites: 3 base, 4 forced-colors.
assert(JSON.stringify(override.map(([layer, selector, prop]) =>
  [layer, selector, prop])) === JSON.stringify([
    [0, '.room.on', 'border-color'],
    [0, '.m:hover', 'border-color'],
    [0, '.m .tc-msg__body', 'margin-top'],
    [4, 'header, .card, .m, .item, .tc-order-card', 'border-color'],
    [4, '.tc-msg--owner', 'border-inline-start-color'],
    [4, '.tc-msg--order', 'border-inline-start-color'],
    [4, '.m:focus-within', 'outline-color'],
  ]), 'proof longhand override sites drifted');
// No block mixes shorthand + same-family longhand
// (later wins, earlier is dead paint).
const FAMILY = {
  'border': ['border-color', 'border-inline-start-color'],
  'border-bottom': ['border-color'],
  'border-inline-start': ['border-inline-start-color'],
  'margin': ['margin-top'],
  'outline': ['outline-color'],
};
for (const [layer, selector, rows] of blocks) {
  const props = rows.map(([prop]) => prop);
  for (const [short, longs] of Object.entries(FAMILY)) {
    assert(!(props.includes(short) &&
      longs.some(long => props.includes(long))),
      'proof shorthand/longhand collision layer ' + layer + ' ' + selector);
  }
}
// outline-offset is not reset by outline: 2 rings.
assert(JSON.stringify(blocks
  .filter(([, , rows]) => rows.some(([prop]) => prop === 'outline-offset'))
  .map(([layer, selector]) => [layer, selector])) === JSON.stringify([
    [0, '.m:focus-within'], [4, '.room.on'],
  ]), 'proof outline-offset sites drifted');
// Arity = facets named, rest reset. Box never
// four-value; border full solid; background 1 token.
const arity = value => {
  let depth = 0;
  let parts = 1;
  for (const ch of value) {
    if (ch === '(') depth += 1;
    else if (ch === ')') depth -= 1;
    else if (ch === ' ' && depth === 0) parts += 1;
  }
  return parts;
};
const census = prop => {
  const out = {};
  for (const [, , at, value] of decls) {
    if (at === prop) out[arity(value)] = (out[arity(value)] || 0) + 1;
  }
  return out;
};
assert(JSON.stringify(census('padding')) ===
  JSON.stringify({ 1: 6, 2: 4, 3: 1 }), 'proof padding arity drifted');
assert(JSON.stringify(census('margin')) ===
  JSON.stringify({ 1: 1, 3: 1 }), 'proof margin arity drifted');
const borderFamily = decls.filter(([, , prop]) =>
  prop === 'border' || prop === 'border-bottom' ||
  prop === 'border-inline-start');
assert(borderFamily.length === 8 &&
  borderFamily.every(([, , , value]) =>
    arity(value) === 3 && value.split(' ')[1] === 'solid'),
  'proof border shorthand shape drifted');
assert(decls.filter(([, , prop]) => prop === 'background')
  .every(([, , , value]) => /^var\(--tc-[a-z-]+\)$/.test(value)),
  'proof background shorthand must stay one bare token');
assert(decls.filter(([, , prop]) =>
  prop === 'border-radius' || prop === 'gap' ||
  prop === 'scroll-padding-block' || prop === 'outline')
  .every(([, , prop, value]) =>
    arity(value) === (prop === 'outline' ? 3 : 1)),
  'proof radius/gap/scroll/outline arity drifted');
// Transition reset: token is the whole timing story.
assert(JSON.stringify(decls.filter(([, , prop]) => prop === 'transition')
  .map(([, selector, , value]) => [selector, value])) ===
  JSON.stringify([
    ['.room', 'background-color var(--tc-motion-badge), ' +
      'border-color var(--tc-motion-badge)'],
    ['.m', 'border-color var(--tc-motion-badge)'],
    ['.room, .m', 'none'],
  ]), 'proof transition shorthand sites drifted');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged),
  'proof piece must carry no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer interaction');
assert(page.split('<style').length === 2,
  'PAGE must keep exactly one style block');
console.log('page-proof-main-design52-ok');
