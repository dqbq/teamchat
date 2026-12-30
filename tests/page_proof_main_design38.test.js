'use strict';
/* PAGE proof-piece literal-value guard
   (design-38, leader #2296, opinion #2307,
   owner #1566 verdict gate): PROOF ONLY --
   premium design verdict pending, so no live
   look change: no PAGE edit, no staged
   proof-main.css edit. Distinct from design-37
   (declaration-property inventory), design-36
   (conditional layers) and design-26 (token
   scale table): this guard pins every raw
   literal the owner is judging where a token
   does not speak -- exactly 46 numeric
   literals across 25 distinct values, in only
   five units (px/em/%/fr/ch). No viewport or
   root-relative unit can fork the proof by
   window or root font size, no physical unit
   (pt/cm/mm/in) can fork it by medium, and
   no time or angle literal can retime or
   rotate it: transitions stay token-timed.
   Every calc() is the same one-pixel nudge on
   a token, the only min() is the message
   measure, and minmax() only guards the
   centre column against overflow. Keyword
   values are a closed set too (solid/none/
   system colours), so no new paint keyword
   enters unreviewed. Token-only, no raw
   hex/emoji, composer untouched (ui lane).
   Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');
const values = [...bare.matchAll(/\{([^{}]*)\}/g)]
  .flatMap(([, body]) => body.split(';').filter(Boolean))
  .filter(decl => decl.includes(':'))
  .map(decl => decl.slice(decl.indexOf(':') + 1).trim());
assert(values.length === 104,
  'proof declaration count drifted: ' + values.length);
const joined = values.join(' ');
const novar = joined.replace(/var\([^)]*\)/g, 'VAR');

// (1) exact numeric-literal inventory: 46
//     literals, 25 distinct, nothing raw can
//     drift or enter the judged proof unseen.
const literals = novar.match(/-?\d*\.?\d+(?:[a-z%]+)?/g) || [];
const census = {};
for (const literal of literals) {
  census[literal] = (census[literal] || 0) + 1;
}
assert(literals.length === 46,
  'proof numeric literal count drifted: ' + literals.length);
assert(JSON.stringify(Object.entries(census).sort()) ===
  JSON.stringify(Object.entries({
    '-.01em': 1, '-.02em': 1, '-2px': 1, '.005em': 1,
    '.02em': 1, '.12em': 1, '0': 8, '1.15': 1,
    '1.5': 1, '1.55': 2, '1.6': 1, '100%': 2,
    '1440px': 1, '1fr': 2, '1px': 9, '2px': 3,
    '300px': 1, '3px': 1, '5': 1, '650': 1,
    '700': 2, '72ch': 1, '750': 1, '800': 1,
    '94%': 1
  }).sort()),
  'proof numeric literal inventory drifted: ' +
    JSON.stringify(census));

// (2) five units only, exact census: px for
//     hairlines/rails, em for tracking, % for
//     measure, fr for the centre column, ch
//     for the message measure. No viewport,
//     root-relative, physical, time or angle
//     unit may fork or retime the proof.
const units = {};
for (const literal of literals) {
  const unit = literal.replace(/^-?\d*\.?\d+/, '');
  if (unit) units[unit] = (units[unit] || 0) + 1;
}
assert(JSON.stringify(Object.entries(units).sort()) ===
  JSON.stringify(Object.entries(
    { '%': 3, ch: 1, em: 5, fr: 2, px: 16 }).sort()),
  'proof unit census drifted: ' + JSON.stringify(units));
assert(!/\d(?:vw|vh|svw|svh|dvw|dvh|vmin|vmax|rem|pt|pc|cm|mm|in|ex|lh|rlh|deg|rad|grad|turn|ms|s)\b/
    .test(novar),
  'proof must carry no viewport/root/physical/time/angle unit');

// (3) functions are closed too: 75 token
//     references carry the design, every
//     calc() is the same calc(token + 1px)
//     nudge, min() is only the message
//     measure, minmax() only the overflow
//     guard on the centre column.
assert((joined.match(/var\(/g) || []).length === 75,
  'proof token reference count drifted');
assert((joined.match(/calc\(/g) || []).length === 4 &&
  values.filter(value => value.includes('calc('))
    .every(value => /^calc\(var\(--tc-[\w-]+\) \+ 1px\)$/.test(value)),
  'every proof calc() must be calc(token + 1px)');
assert((joined.match(/\bmin\(/g) || []).length === 1 &&
  joined.includes('min(72ch, 94%)'),
  'proof min() must be only the message measure');
assert((joined.match(/minmax\(/g) || []).length === 2 &&
  (joined.match(/minmax\(0, 1fr\)/g) || []).length === 2,
  'proof minmax() must be only minmax(0, 1fr)');
assert(!/\b(?:clamp|env|attr|counter|rgb|rgba|hsl|hsla|oklch|lab|lch|color-mix)\(/
    .test(joined),
  'proof must carry no other value function');

// (4) keyword values are a closed set: solid
//     hairlines, none where elevation/transition
//     is handed back, system colours under
//     forced-colors, and one each of sticky,
//     uppercase, inset, stretch, tabular-nums
//     and transparent. No new paint keyword
//     (dashed, dotted, double, groove, currentColor
//     as a value, inherit/initial/unset/revert)
//     enters the judged proof unreviewed.
const keyword = word =>
  (novar.match(new RegExp('\\b' + word + '\\b', 'g')) || []).length;
assert(keyword('solid') === 10 && keyword('none') === 4 &&
  keyword('Highlight') === 3 && keyword('CanvasText') === 2,
  'proof keyword census drifted');
for (const once of ['sticky', 'uppercase', 'inset',
    'stretch', 'tabular-nums', 'transparent']) {
  assert(keyword(once) === 1,
    'proof keyword ' + once + ' must appear once');
}
for (const banned of ['dashed', 'dotted', 'double',
    'groove', 'ridge', 'currentColor', 'inherit',
    'initial', 'unset', 'revert', 'auto', 'normal',
    'bold', 'bolder', 'lighter', 'italic', 'oblique']) {
  assert(keyword(banned) === 0,
    'proof must not use keyword value ' + banned);
}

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

console.log('page-proof-main-design38-ok');
