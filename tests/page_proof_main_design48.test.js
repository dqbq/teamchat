'use strict';
/* PAGE proof-piece selector-list grouping
   guard (design-48, leader #2722, owner
   #1566 verdict gate): PROOF ONLY --
   premium design verdict pending, so no
   live look change: no PAGE edit, no
   staged proof-main.css edit. Distinct
   from design-40 (declarations grouped
   into blocks), design-44 (which
   selectors each layer restyles, lists
   expanded away), design-46 (which
   selector-property pairs) and design-47
   (revisit values): none pin WHICH
   selectors share one rule through a
   comma list. Sharing is coupling -- one
   invalid selector in a list drops the
   whole rule in CSS, and every member
   takes the identical declarations -- so
   the owner judges the groups, not only
   their members. Exactly 4 of 35 rules
   group selectors (31 solo, 43 selector
   instances): the base item/order-card
   pair, the contrast muted-text trio,
   the reduced-motion pair and the
   forced-colors repaint five; the narrow
   layer groups nothing, reflowing each
   selector on its own. Token-only, no
   raw hex/emoji, composer untouched (ui
   lane). Static guard; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// Split the staged piece into its top-level
// @media layers, brace-matched, in source order.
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
  layers.push([m[1].trim().replace(/\s+/g, ' '),
    bare.slice(start, j - 1)]);
}
assert(JSON.stringify(layers.map(([name]) => name)) ===
  JSON.stringify(['screen',
    'screen and (max-width: 900px)',
    '(prefers-contrast: more)',
    '(prefers-reduced-motion: reduce)',
    '(forced-colors: active)']),
  'proof media layer order drifted');

// Rules in source order, selector list kept
// whole: [layer index, [selectors], [props]].
// A list member is never empty (a stray or
// trailing comma invalidates the rule) and
// never repeats inside its own list.
const rules = [];
layers.forEach(([, body], layer) => {
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)\}/g)) {
    const selectors = rule[1].split(',')
      .map(s => s.trim().replace(/\s+/g, ' '));
    assert(selectors.every(Boolean),
      'proof selector list has an empty member');
    assert(new Set(selectors).size === selectors.length,
      'proof selector list repeats a member: ' +
        selectors.join(','));
    const props = rule[2].split(';')
      .filter(d => d.includes(':'))
      .map(d => d.split(':')[0].trim());
    rules.push([layer, selectors, props]);
  }
});
assert(rules.length === 35,
  'proof rule count drifted: ' + rules.length);
const instances = rules.reduce(
  (n, [, selectors]) => n + selectors.length, 0);
assert(instances === 43,
  'proof selector instance count drifted: ' + instances);

// Grouping census: 31 solo rules, 4 grouped,
// sizes 2/3/2/5 in source order, widest the
// forced-colors repaint. Per layer exactly
// one group except narrow, which groups
// nothing: reflow stays selector by selector.
const grouped = rules.filter(([, s]) => s.length > 1);
assert(grouped.length === 4 &&
  rules.length - grouped.length === 31,
  'proof grouped/solo rule census drifted');
assert(JSON.stringify(grouped.map(([, s]) => s.length)) ===
  JSON.stringify([2, 3, 2, 5]),
  'proof selector-list size sequence drifted');
const perLayer = [0, 1, 2, 3, 4].map(layer =>
  grouped.filter(([at]) => at === layer).length);
assert(JSON.stringify(perLayer) ===
  JSON.stringify([1, 0, 1, 1, 1]),
  'proof per-layer grouping census drifted');
assert(grouped.reduce((n, [, s]) => n + s.length, 0) === 12,
  'proof grouped selector instance count drifted');

// The exact groups, layer and shared
// properties included: item and order card
// share one card shell in base; contrast
// lifts the three muted meta selectors by
// color alone; reduced-motion stills room
// and message by transition alone; forced-
// colors hands five surfaces to system
// border and no shadow. Regrouping any
// member silently re-couples its paint to
// the others, so membership is pinned.
assert(JSON.stringify(grouped) === JSON.stringify([
  [0, ['.item', '.tc-order-card'],
    ['padding', 'border', 'border-radius', 'line-height']],
  [2, ['.card h3', '.tc-app-header__sub', '.tc-msg__id'],
    ['color']],
  [3, ['.room', '.m'], ['transition']],
  [4, ['header', '.card', '.m', '.item', '.tc-order-card'],
    ['border-color', 'box-shadow']],
]), 'proof selector-list groups drifted');

// Solo ownership: every selector but one
// also owns a solo rule somewhere, so its
// judged look is never only the shared
// shell. .item alone never stands solo --
// it exists purely as the shared card
// shell, in base and forced-colors alike.
const solo = new Set(rules.filter(([, s]) => s.length === 1)
  .map(([, s]) => s[0]));
const all = [...new Set(rules.flatMap(([, s]) => s))];
assert(all.length === 23,
  'proof unique selector count drifted: ' + all.length);
assert(JSON.stringify(all.filter(s => !solo.has(s))) ===
  JSON.stringify(['.item']),
  'proof never-solo selector set drifted');
assert(rules.filter(([, s]) => s.includes('.item'))
  .every(([, s]) => s.length > 1),
  'proof .item must only appear grouped');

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

console.log('page-proof-main-design48-ok');
