'use strict';
/* PAGE proof embedded-identifier guard
   (design-56, leader ~#3010, opinion #3027,
   owner #1566 HELD): PROOF ONLY, no PAGE/staged
   edit, no live look change. Distinct from 55
   (precision), 54 (unit), 53 (sign), 52
   (shorthand), 50 (value form -- bare keywords
   only), 38 (literal values): none judge the
   identifiers EMBEDDED in composite values.
   35 non-var identifiers: 12 bare, 16 embedded,
   7 function names. solid x10, transparent,
   inset and a third Highlight hide inside
   shorthands; solid->dashed or an inset drop
   repaints the judged piece while every token
   and literal census stays green. Composer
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
assert(decls.length === 104, 'proof declaration count drifted');
assert((bare.match(/var\(--tc-/g) || []).length === 75,
  'proof token-reference census drifted');
// Strip var(...) token names and numeric literals
// with units, leaving identifier text only.
const stripVar = value => {
  let out = '';
  for (let i = 0; i < value.length;) {
    if (value.startsWith('var(', i)) {
      let depth = 1; i += 4;
      while (depth > 0) {
        if (value[i] === '(') depth += 1;
        else if (value[i] === ')') depth -= 1;
        i += 1;
      }
      out += ' VAR ';
    } else { out += value[i]; i += 1; }
  }
  return out;
};
const NUM = /[+-]?(?:\d+\.?\d*|\.\d+)(?:[a-z%]+)?/g;
// Role: function (paren follows), bare, embedded.
const rows = [];
decls.forEach(([layer, sel, prop, value], di) => {
  const text = stripVar(value).replace(NUM, ' ');
  for (const m of text.matchAll(/[A-Za-z][A-Za-z-]*/g)) {
    if (m[0] === 'VAR') continue;
    const role = text[m.index + m[0].length] === '(' ? 'function'
      : value === m[0] ? 'bare' : 'embedded';
    rows.push([layer, sel, prop, value, m[0], role, di]);
  }
});
assert(rows.length === 35, 'identifier census drifted');
const ROLES = ['bare', 'embedded', 'function'];
assert(eq(ROLES.map(r => rows.filter(x => x[5] === r).length),
  [12, 16, 7]), 'identifier role census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  rows.filter(x => x[0] === l).length), [24, 2, 0, 1, 8]),
  'per-layer identifier census drifted');
assert(eq(ROLES.map(r => [0, 1, 2, 3, 4].map(l =>
  rows.filter(x => x[5] === r && x[0] === l).length)),
  [[5, 0, 0, 1, 6], [14, 0, 0, 0, 2], [5, 2, 0, 0, 0]]),
  'per-layer role census drifted');
// 32 declarations carry an identifier, 72 carry
// none (pure token or pure literal geometry).
assert(new Set(rows.map(x => x[6])).size === 32,
  'identifier-bearing declaration count drifted');
const counts = role => {
  const c = {};
  for (const x of rows) if (x[5] === role) c[x[4]] = (c[x[4]] || 0) + 1;
  return c;
};
assert(eq(counts('embedded'), { solid: 10, transparent: 1,
  'background-color': 1, 'border-color': 2, inset: 1, Highlight: 1 }),
  'embedded identifier set drifted');
assert(eq(counts('function'), { minmax: 2, calc: 4, min: 1 }) &&
  eq(counts('bare'), { sticky: 1, uppercase: 1, none: 4,
    'tabular-nums': 1, stretch: 1, CanvasText: 2, Highlight: 2 }),
  'function/bare identifier set drifted');
assert(new Set(rows.map(x => x[4])).size === 15,
  'distinct identifier census drifted');
// Highlight appears 3 times, not the 2 bare uses
// design-50 counts: the third is embedded in the
// forced-colors outline shorthand.
assert(rows.filter(x => x[4] === 'Highlight').length === 3 &&
  eq(rows.filter(x => x[4] === 'Highlight' && x[5] === 'embedded')
    .map(x => [x[0], x[1], x[2]]), [[4, '.room.on', 'outline']]),
  'embedded Highlight site drifted');
// Embedded sites, exact and in source order: the
// hairline/rail/focus strokes, the one transparent
// room border, the inset active-room rail, and
// the paint-only transition property names.
assert(eq(rows.filter(x => x[5] === 'embedded')
  .map(x => [x[0], x[1], x[2], x[4]]), [
    [0, 'header', 'border-bottom', 'solid'],
    [0, '.card', 'border', 'solid'],
    [0, '.room', 'border', 'solid'],
    [0, '.room', 'border', 'transparent'],
    [0, '.room', 'transition', 'background-color'],
    [0, '.room', 'transition', 'border-color'],
    [0, '.room.on', 'box-shadow', 'inset'],
    [0, '.m', 'border', 'solid'],
    [0, '.m', 'transition', 'border-color'],
    [0, '.m:focus-within', 'outline', 'solid'],
    [0, '.tc-msg--owner', 'border-inline-start', 'solid'],
    [0, '.tc-msg--order', 'border-inline-start', 'solid'],
    [0, '.item, .tc-order-card', 'border', 'solid'],
    [0, '.tc-order-card', 'border-inline-start', 'solid'],
    [4, '.room.on', 'outline', 'solid'],
    [4, '.room.on', 'outline', 'Highlight'],
  ]), 'embedded identifier sites drifted');
// solid is always the middle of three components
// (width, style, colour) -- never a lone style
// keyword that a later shorthand could reset.
for (const [, , , value] of decls.filter(d => d[3].includes('solid'))) {
  const parts = value.split(' ');
  assert(parts.length === 3 && parts[1] === 'solid',
    'solid left middle-component position: ' + value);
}
// Function names are closed and property-owned:
// calc only sizes type, min only caps the message
// measure, minmax only tracks the main grid.
assert(eq(rows.filter(x => x[5] === 'function')
  .map(x => [x[0], x[1], x[2], x[4]]), [
    [0, 'main', 'grid-template-columns', 'minmax'],
    [0, '.card .tc-room-header__title', 'font-size', 'calc'],
    [0, '.room', 'font-size', 'calc'],
    [0, '.m', 'max-width', 'min'],
    [0, '.m', 'font-size', 'calc'],
    [1, 'main', 'grid-template-columns', 'minmax'],
    [1, '.tc-msg--owner .tc-msg__body', 'font-size', 'calc'],
  ]), 'function identifier sites drifted');
// Case discipline: only the two forced-colors
// system colours are capitalised; every other
// identifier is lowercase, hyphenated only in
// transition property names and tabular-nums.
assert(eq(rows.filter(x => /^[A-Z]/.test(x[4])).map(x => x[4]).sort(),
  ['CanvasText', 'CanvasText', 'Highlight', 'Highlight', 'Highlight']) &&
  eq(rows.filter(x => x[4].includes('-')).map(x => x[4]).sort(),
    ['background-color', 'border-color', 'border-color', 'tabular-nums']),
  'identifier case/hyphen discipline drifted');
// Absent keyword families: no other border style,
// positioning, display, alignment, weight, CSS-wide
// or colour keyword may enter unseen; no vendor
// prefix, no currentColor fallback paint.
const seen = new Set(rows.map(x => x[4]));
for (const word of ['dashed', 'dotted', 'double', 'groove', 'ridge',
  'hidden', 'absolute', 'fixed', 'relative', 'static', 'block',
  'flex', 'grid', 'inline', 'auto', 'bold', 'normal', 'left',
  'right', 'center', 'visible', 'pointer', 'inherit', 'initial',
  'unset', 'revert', 'currentColor', 'clamp', 'max', 'rgb', 'hsl',
  'url', 'translate', 'rotate', 'scale']) {
  assert(!seen.has(word), 'unjudged identifier entered proof: ' + word);
}
assert(!/-(webkit|moz|ms|o)-/.test(bare),
  'vendor-prefixed identifier in proof');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design56-ok');
