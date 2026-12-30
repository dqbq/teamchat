'use strict';
/* PAGE proof background-paint morphology
   guard (design-67, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 66 (grid tracks), 32 (colour
   token roles) and 33 (flat/no-fetch surfaces):
   none classify the background declarations
   as one morphology. Only 7 of 104
   declarations paint a background, all in the
   base layer, each one bare surface token:
   body alone on --tc-bg, header/.card/owner
   on --tc-surface, room hover/selected and
   the message card on --tc-surface-raised.
   No background longhand, image, gradient,
   layer list or system colour anywhere, so
   narrow, contrast, motion and forced layers
   repaint nothing. A background-color or
   image slipped in would repaint the shell
   under the owner while the border, shadow
   and outline guards stay green. Composer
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
// value], source order; background is facet.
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
const paint = decls.filter(([, , p]) =>
  p === 'background' || p.startsWith('background-'));
assert(paint.length === 7, 'background declaration census drifted');
assert(eq([0, 1, 2, 3, 4].map(l =>
  paint.filter(([x]) => x === l).length), [7, 0, 0, 0, 0]),
  'per-layer background census drifted: narrow, contrast, ' +
  'motion and forced layers must repaint nothing');
assert(eq(paint.map(([l, s, p, v]) => l + '|' + s + '|' + p + '|' + v), [
  '0|body|background|var(--tc-bg)',
  '0|header|background|var(--tc-surface)',
  '0|.card|background|var(--tc-surface)',
  '0|.room:hover|background|var(--tc-surface-raised)',
  '0|.room.on|background|var(--tc-surface-raised)',
  '0|.m|background|var(--tc-surface-raised)',
  '0|.tc-msg--owner|background|var(--tc-surface)',
]), 'background selector/property/value binding drifted');
// One bare token per paint: no layer list, no
// image, gradient, keyword or system colour.
assert(eq(tally(paint.map(([, , , v]) => v)), {
  'var(--tc-bg)': 1, 'var(--tc-surface)': 3,
  'var(--tc-surface-raised)': 3,
}), 'background token census drifted');
assert(paint.every(([, , , v]) => /^var\(--tc-[a-z-]+\)$/.test(v)),
  'every background must be one bare token, never a list');
for (const part of ['background-color', 'background-image',
    'background-position', 'background-size', 'background-repeat',
    'background-clip', 'background-origin', 'background-attachment',
    'background-blend-mode']) {
  assert(!decls.some(([, , p]) => p === part),
    'background longhand entered the proof: ' + part);
}
// Surface set is exactly the card-shadow set:
// the three --tc-surface paints are the three
// selectors carrying the shadow token, so a
// surface never floats unshadowed or a raised
// paint borrows elevation.
const surface = paint.filter(([, , , v]) => v === 'var(--tc-surface)')
  .map(([, s]) => s);
const shadowed = decls.filter(([, , p, v]) =>
  p === 'box-shadow' && v === 'var(--tc-shadow-card)').map(([, s]) => s);
assert(eq(surface, ['header', '.card', '.tc-msg--owner']),
  'surface paint selectors drifted');
assert(eq(shadowed, surface),
  'surface paint and card shadow must name the same selectors');
// Raised set and state asymmetry: room paints
// only in its hover/selected states, both the
// same raised token, while the message card
// rests raised and its hover repaints border
// only, never background.
const raised = paint.filter(([, , , v]) =>
  v === 'var(--tc-surface-raised)').map(([, s]) => s);
assert(eq(raised, ['.room:hover', '.room.on', '.m']),
  'raised paint selectors drifted');
assert(!decls.some(([, s, p]) => s === '.room' && p === 'background'),
  'resting room must paint no background of its own');
assert(!decls.some(([, s, p]) => s === '.m:hover' && p === 'background'),
  'message hover must repaint border only, never background');
// Owner override: the owner paint comes after
// the message paint in source order and steps
// down from raised to surface, never colour
// alone -- its rail and shadow ride along.
const at = sel => decls.findIndex(([, s, p]) =>
  s === sel && p === 'background');
assert(at('.tc-msg--owner') > at('.m'),
  'owner background must override the message background');
assert(decls.some(([l, s, p, v]) => l === 0 &&
  s === '.tc-msg--owner' && p === 'border-inline-start' &&
  v === 'var(--tc-space-1) solid var(--tc-owner-accent)'),
  'owner surface paint must ride its rail');
// Unpainted regions inherit: shell, log and
// item/order rows declare no background, and
// body is the sole --tc-bg paint under text.
for (const sel of ['main', '#log', '.item, .tc-order-card']) {
  assert(!decls.some(([, s, p]) => s === sel && p === 'background'),
    'region must inherit its background: ' + sel);
}
assert(decls.some(([l, s, p, v]) => l === 0 && s === 'body' &&
  p === 'color' && v === 'var(--tc-text)'),
  'body background must ride the text token');
// The only background-color mention anywhere
// is the room transition naming what animates;
// no declaration paints through the longhand.
const mentions = decls.filter(([, , , v]) => v.includes('background-color'));
assert(eq(mentions.map(([, s, p]) => s + '|' + p), ['.room|transition']),
  'background-color may live only in the room transition');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged.replace(/#log\b/g, '')),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged), 'no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer');
assert(page.split('<style').length === 2, 'one style block');
console.log('page-proof-main-design67-ok');
