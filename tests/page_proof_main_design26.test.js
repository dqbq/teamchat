'use strict';
/* PAGE proof-piece scale proof (design-26, leader
   #1832, opinion #1836, owner #1566 verdict gate):
   PROOF ONLY -- premium design verdict pending, so
   no live visual changes: no PAGE edit, no staged
   proof-main.css edit. Distinct from design-23
   (contrast ratios) and design-25 (token closure):
   this guard proves the scale table the owner is
   judging -- spacing on a strict 4px grid, type
   hierarchy meta<body<owner<brand, radius order --
   parsed from tokens.css AND shipped PAGE :root,
   asserting the two registries agree exactly, so
   the staged proof can never drift from what the
   owner actually sees. Staged padding/margin/gap
   must spend spacing tokens only, never raw px.
   Token-only, no raw hex/emoji, composer untouched
   (ui lane). Static guard; CI judge, no local test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
function px(text, name, where) {
  const m = text.match(new RegExp(name + ':\\s*(\\d+)px'));
  assert(m, where + ' missing px token ' + name);
  return Number(m[1]);
}
function scale(names, expected, label) {
  const stagedVals = names.map(n => px(tokens, n, 'tokens.css'));
  const pageVals = names.map(n => px(root[1], n, 'PAGE :root'));
  assert.deepStrictEqual(pageVals, stagedVals,
    label + ' scale drift tokens.css vs PAGE: ' +
    stagedVals + ' vs ' + pageVals);
  assert.deepStrictEqual(stagedVals, expected,
    label + ' scale table changed: ' + stagedVals);
  for (let i = 1; i < stagedVals.length; i++) {
    assert(stagedVals[i] > stagedVals[i - 1],
      label + ' scale not strictly increasing: ' + stagedVals);
  }
  return stagedVals;
}

// (1) spacing: exact 4px-grid table, both registries
const space = scale(
  ['--tc-space-1', '--tc-space-2', '--tc-space-3',
   '--tc-space-4', '--tc-space-6', '--tc-space-8'],
  [4, 8, 12, 16, 24, 32], 'spacing');
for (const v of space) {
  assert(v % 4 === 0, 'spacing off 4px grid: ' + v);
}
assert(space[5] === 8 * space[0], 'space-8 must be 8x space-1');
assert(space[3] === 4 * space[0], 'space-4 must be 4x space-1');

// (2) type hierarchy: meta 12 < body 14 < owner 16 < brand 20
const type = scale(
  ['--tc-font-size-sm', '--tc-font-size-md',
   '--tc-font-size-lg', '--tc-font-size-xl'],
  [12, 14, 16, 20], 'type');
for (let i = 1; i < type.length; i++) {
  assert(type[i] - type[i - 1] >= 2,
    'type steps must stay distinguishable: ' + type);
}
assert(staged.includes('.tc-msg--owner .tc-msg__body {\n' +
  '    font-size: var(--tc-font-size-lg);'),
  'owner body must sit on the lg type step');
assert(staged.includes('font-size: var(--tc-font-size-xl);'),
  'brand title must sit on the xl type step');
assert(staged.includes('.tc-msg__id {\n' +
  '    color: var(--tc-text-muted);\n' +
  '    font-size: var(--tc-font-size-sm);'),
  'meta line must sit on the sm type step');

// (3) radius order, card radius aligned to space-4
const radius = scale(
  ['--tc-radius-sm', '--tc-radius-md',
   '--tc-radius-lg', '--tc-radius-pill'],
  [6, 10, 16, 999], 'radius');
assert(radius[2] === space[3], 'radius-lg must equal space-4');
assert(staged.includes('border-radius: var(--tc-radius-lg);'),
  'proof cards must use radius-lg');
assert(staged.includes('border-radius: var(--tc-radius-md);'),
  'proof rows must use radius-md');

// (4) staged spacing spends tokens only, never raw px
const decls = [...staged.matchAll(
  /(?:^|[\s{;])((?:scroll-)?(?:padding|margin|gap)[a-z-]*)\s*:\s*([^;]+);/gm)];
assert(decls.length >= 15,
  'staged spacing declarations collapsed: ' + decls.length);
for (const [, prop, value] of decls) {
  assert(!/\dpx/.test(value),
    'raw px in staged ' + prop + ': ' + value.trim());
  assert(value.trim() === '0' || /var\(--tc-space-\d\)/.test(value),
    'staged ' + prop + ' must spend a spacing token: ' + value.trim());
}
for (const n of [1, 2, 3, 4, 6]) {
  assert(staged.includes('var(--tc-space-' + n + ')'),
    'proof piece must exercise space-' + n);
}

assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged),
  'proof piece must carry no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer interaction');
assert(page.split('<style').length === 2,
  'PAGE must keep exactly one style block');

console.log('page-proof-main-design26-ok');
