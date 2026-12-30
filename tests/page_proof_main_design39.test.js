'use strict';
/* PAGE proof-piece selector/specificity guard
   (design-39, leader #2326, opinion #2340,
   owner #1566 verdict gate): PROOF ONLY --
   premium design verdict pending, so no live
   look change: no PAGE edit, no staged
   proof-main.css edit. Distinct from design-38
   (literal values), design-37 (declaration
   vocabulary), design-36 (conditional layers)
   and design-29 (cascade force): this guard
   pins WHO the proof may paint and how hard
   each rule may push. Exactly 35 rules carry
   43 selectors over 23 distinct selector
   strings, so no new target enters the judged
   piece unseen and no existing target is
   quietly dropped or duplicated. Specificity
   is capped component-wise: one ID selector
   in the whole piece (#log, once), class-level
   weight at most 2, at most one element name
   per selector, and the class-level census is
   exact (7 bare / 26 single / 10 double), so
   nothing can outrank the owner/order rails
   or the focus ring by stealth. Reach is
   descendant-only: no child, sibling,
   universal, attribute or namespace selector,
   no pseudo-element, and pseudo-classes are
   closed to hover x2 and focus-within x2 --
   the two affordances design-35 pinned.
   Token-only, no raw hex/emoji, composer
   untouched (ui lane). Static guard; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');
const preludes = [...bare.matchAll(/([^{}]+)\{/g)]
  .map(([, prelude]) => prelude.trim())
  .filter(prelude => prelude && !prelude.startsWith('@'));
assert(preludes.length === 35,
  'proof rule count drifted: ' + preludes.length);
const selectors = preludes
  .flatMap(prelude => prelude.split(','))
  .map(selector => selector.trim().replace(/\s+/g, ' '));
assert(selectors.length === 43,
  'proof selector count drifted: ' + selectors.length);

// (1) exact distinct-selector inventory: the
//     23 targets the owner is judging, no more.
assert(JSON.stringify([...new Set(selectors)].sort()) ===
  JSON.stringify([
    '#log', '.card', '.card .tc-room-header__title',
    '.card h3', '.item', '.m', '.m .tc-msg__body',
    '.m:focus-within', '.m:hover', '.room',
    '.room.on', '.room:hover', '.tc-app-header__sub',
    '.tc-app-header__title', '.tc-msg--order',
    '.tc-msg--owner', '.tc-msg--owner .tc-msg__body',
    '.tc-msg__agent', '.tc-msg__id', '.tc-order-card',
    'body', 'header', 'main'
  ]),
  'proof distinct selector inventory drifted: ' +
    JSON.stringify([...new Set(selectors)].sort()));

// (2) specificity ceiling, component-wise: one
//     ID in the piece, class-level weight (class
//     + pseudo-class) at most 2 with an exact
//     7/26/10 census, at most one element name
//     per selector across 8 occurrences naming
//     only body/header/main/h3.
const count = (selector, re) =>
  (selector.match(re) || []).length;
const ids = selectors.map(s => count(s, /#/g));
assert(ids.reduce((a, b) => a + b, 0) === 1 &&
  selectors[ids.indexOf(1)] === '#log',
  'proof must carry exactly one ID selector, #log');
const classLevel = selectors.map(s =>
  count(s, /\./g) + count(s, /:(?!:)[a-z-]+/g));
assert(Math.max(...classLevel) === 2,
  'proof class-level specificity ceiling drifted');
const census = [0, 0, 0];
for (const level of classLevel) census[level] += 1;
assert(JSON.stringify(census) === JSON.stringify([7, 26, 10]),
  'proof class-level census drifted: ' + JSON.stringify(census));
const elements = selectors.map(s =>
  s.split(' ').filter(part => /^[a-z]/.test(part)));
assert(elements.every(list => list.length <= 1) &&
  elements.filter(list => list.length === 1).length === 8 &&
  JSON.stringify([...new Set(elements.flat())].sort()) ===
    JSON.stringify(['body', 'h3', 'header', 'main']),
  'proof element-selector reach drifted');

// (3) reach is descendant-only and state is
//     closed: no child/sibling/universal/
//     attribute/namespace selector, no
//     pseudo-element, pseudo-classes exactly
//     hover x2 and focus-within x2.
for (const selector of selectors) {
  assert(!/[>+~*[\]|]/.test(selector),
    'proof selector reach widened: ' + selector);
  assert(!selector.includes('::'),
    'proof must carry no pseudo-element: ' + selector);
}
const pseudos = selectors
  .flatMap(s => s.match(/:[a-z-]+/g) || []).sort();
assert(JSON.stringify(pseudos) === JSON.stringify(
  [':focus-within', ':focus-within', ':hover', ':hover']),
  'proof pseudo-class set drifted: ' + JSON.stringify(pseudos));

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

console.log('page-proof-main-design39-ok');
