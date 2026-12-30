'use strict';
/* PAGE proof-piece declaration-repetition
   guard (design-49, owner #1566 verdict
   gate): PROOF ONLY -- premium design
   verdict pending, so no live look change:
   no PAGE edit, no staged proof-main.css
   edit. Distinct from design-46 (which
   selector-property pairs exist), design-47
   (revisit values vs base) and design-48
   (which selectors share one rule): none
   pin WHICH exact declarations repeat
   across rules. A repeated prop:value is
   shared paint the owner judges once but
   sees in several places; editing one copy
   silently forks the look, and a new copy
   silently extends it. Of 104 declarations
   only 73 are unique: 56 occur once, 17
   repeat (7 twice, 7 thrice, 2 four times,
   1 five times) covering 48 instances, so
   nearly half the proof piece is repeated
   paint. Token-only, no raw hex/emoji,
   composer untouched (ui lane). Static
   guard; CI judge, no local build. */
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

// Every declaration as [layer, rule index,
// "prop:value"], whitespace-normalised, in
// source order. Rule index is global, so a
// repeat always names distinct rules below.
const decls = [];
let ruleIndex = 0;
layers.forEach(([, body], layer) => {
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)\}/g)) {
    for (const part of rule[2].split(';')) {
      if (!part.includes(':')) continue;
      const at = part.indexOf(':');
      decls.push([layer, ruleIndex,
        part.slice(0, at).trim() + ':' +
        part.slice(at + 1).trim().replace(/\s+/g, ' ')]);
    }
    ruleIndex += 1;
  }
});
assert(ruleIndex === 35, 'proof rule count drifted: ' + ruleIndex);
assert(decls.length === 104,
  'proof declaration count drifted: ' + decls.length);

// Repetition census: 73 unique declarations,
// histogram 56/7/7/2/1 over occurrence counts
// 1..5, the 17 repeated kinds covering 48 of
// 104 instances. No declaration repeats inside
// its own rule -- every repeat is cross-rule
// shared paint, never dead in-block paint.
const counts = new Map();
for (const [, , decl] of decls) {
  counts.set(decl, (counts.get(decl) || 0) + 1);
}
assert(counts.size === 73,
  'proof unique declaration count drifted: ' + counts.size);
const histogram = [1, 2, 3, 4, 5].map(n =>
  [...counts.values()].filter(c => c === n).length);
assert(JSON.stringify(histogram) ===
  JSON.stringify([56, 7, 7, 2, 1]),
  'proof declaration repetition histogram drifted');
const repeated = [...counts].filter(([, c]) => c > 1);
assert(repeated.length === 17 &&
  repeated.reduce((n, [, c]) => n + c, 0) === 48,
  'proof repeated declaration census drifted');
for (const [decl] of repeated) {
  const rules = decls.filter(([, , d]) => d === decl)
    .map(([, rule]) => rule);
  assert(new Set(rules).size === rules.length,
    'proof declaration repeats in one rule: ' + decl);
}

// The exact repeated set in first-appearance
// order with counts: text colour is the sole
// fivefold paint (body, room title, room,
// message, contrast trio); small type and
// space-3 padding are the fourfold pair; the
// card shell trio (surface, card shadow,
// hairline border) repeats thrice. Adding or
// dropping one copy re-shares the judged look
// without touching any selector, so the set
// itself is pinned, not only its size.
assert(JSON.stringify(repeated) === JSON.stringify([
  ['color:var(--tc-text)', 5],
  ['line-height:1.55', 2],
  ['background:var(--tc-surface)', 3],
  ['box-shadow:var(--tc-shadow-card)', 3],
  ['color:var(--tc-text-muted)', 3],
  ['font-size:var(--tc-font-size-sm)', 4],
  ['border:1px solid var(--tc-border)', 3],
  ['border-radius:var(--tc-radius-lg)', 2],
  ['font-weight:700', 2],
  ['padding:var(--tc-space-3)', 4],
  ['border-radius:var(--tc-radius-md)', 2],
  ['font-size:calc(var(--tc-font-size-md) + 1px)', 3],
  ['background:var(--tc-surface-raised)', 3],
  ['gap:var(--tc-space-3)', 2],
  ['padding:var(--tc-space-3) var(--tc-space-4)', 3],
  ['max-width:100%', 2],
  ['box-shadow:none', 2],
]), 'proof repeated declaration set drifted');

// Layer shape of the sharing: per-layer
// declaration counts 86/8/1/1/8 with unique
// 64/6/1/1/7 and within-layer repeated kinds
// 13/1/0/0/1 -- contrast and reduced-motion
// repeat nothing inside themselves. Exactly
// 6 repeated kinds span layers (text colour
// into contrast; space-3 padding, md+1 type,
// gap, card padding and full width into
// narrow), so conditional layers mostly
// re-spend base paint rather than invent it;
// forced-colors shares only box-shadow:none
// with itself, never with the base shadow.
const perLayer = [0, 1, 2, 3, 4].map(layer => {
  const here = decls.filter(([at]) => at === layer);
  const local = new Map();
  for (const [, , decl] of here) {
    local.set(decl, (local.get(decl) || 0) + 1);
  }
  return [here.length, local.size,
    [...local.values()].filter(c => c > 1).length];
});
assert(JSON.stringify(perLayer) === JSON.stringify([
  [86, 64, 13], [8, 6, 1], [1, 1, 0], [1, 1, 0], [8, 7, 1],
]), 'proof per-layer declaration repetition drifted');
const spanning = repeated.filter(([decl]) =>
  new Set(decls.filter(([, , d]) => d === decl)
    .map(([layer]) => layer)).size > 1);
assert(spanning.length === 6,
  'proof cross-layer repeated declaration count drifted');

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

console.log('page-proof-main-design49-ok');
