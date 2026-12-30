'use strict';
/* PAGE proof-piece conditional-revisit
   value-change guard (design-47, leader
   #2638, owner #1566 verdict gate):
   PROOF ONLY -- premium design verdict
   pending, so no live look change: no PAGE
   edit, no staged proof-main.css edit.
   Distinct from design-44 (which selectors
   each layer may restyle), design-45
   (which properties) and design-46 (which
   selector-property pairs each layer may
   declare): none of those look at VALUES.
   This pins that every pair a conditional
   layer revisits actually CHANGES its
   declared value against the base layer.
   A revisit restating the base value is a
   no-op: dead cascade weight that looks
   like a judged conditional change while
   changing nothing, and a later base edit
   would silently diverge from it. Exactly
   16 pairs are revisited (8 narrow, 3
   contrast, 2 reduced-motion, 3 forced-
   colors), each spanning exactly two
   layers, each transition pinned exact
   below; 5 are switch-offs to none (the
   three base shadows under forced-colors,
   both transitions under reduced-motion),
   the other 11 move between token or
   literal values. Token-only, no raw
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

// Declared value per selector-property pair
// per layer: pair -> [[layer index, value]].
// A comma selector list joins each selector
// with each declaration; values are
// whitespace-normalised so a reflowed line
// break alone never counts as a change.
const declared = new Map();
layers.forEach(([, body], layer) => {
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)\}/g)) {
    const selectors = rule[1].split(',')
      .map(s => s.trim()).filter(Boolean);
    const decls = rule[2].split(';')
      .filter(d => d.includes(':'))
      .map(d => [d.split(':')[0].trim(),
        d.slice(d.indexOf(':') + 1)
          .trim().replace(/\s+/g, ' ')]);
    for (const selector of selectors) {
      for (const [prop, value] of decls) {
        const pair = selector + '|' + prop;
        if (!declared.has(pair)) declared.set(pair, []);
        declared.get(pair).push([layer, value]);
      }
    }
  }
});

// Revisited pairs: declared in more than one
// layer. Each must span exactly two layers,
// base first, never twice in one layer, so
// its transition is a single judged step.
const revisited = [...declared.entries()]
  .filter(([, hits]) => hits.length > 1)
  .sort(([a], [b]) => (a < b ? -1 : 1));
assert(revisited.length === 16,
  'proof must revisit exactly 16 pairs');
for (const [pair, hits] of revisited) {
  assert(hits.length === 2,
    'proof pair spans over two layers: ' + pair);
  assert(hits[0][0] === 0 && hits[1][0] > 0,
    'proof revisit must start in base: ' + pair);
}

// No no-op revisit: the conditional value
// differs from the base value, even folded
// to lower case, so every conditional layer
// earns its place by changing something.
for (const [pair, hits] of revisited) {
  assert(hits[0][1] !== hits[1][1],
    'proof no-op revisit restates base: ' + pair);
  assert(hits[0][1].toLowerCase() !==
    hits[1][1].toLowerCase(),
    'proof revisit differs only by case: ' + pair);
}

// Exact transitions, pair -> [conditional
// layer index, base value, conditional
// value]: narrow reflows spacing/type,
// contrast lifts muted text to full text,
// reduced-motion and forced-colors switch
// motion and shadows off. Any value drift
// is a look change the owner must judge.
const transitions = {};
for (const [pair, hits] of revisited) {
  transitions[pair] = [hits[1][0], hits[0][1], hits[1][1]];
}
assert(JSON.stringify(transitions) === JSON.stringify({
  '.card h3|color': [2, 'var(--tc-text-muted)',
    'var(--tc-text)'],
  '.card|box-shadow': [4, 'var(--tc-shadow-card)', 'none'],
  '.card|padding': [1, 'var(--tc-space-4)',
    'var(--tc-space-3)'],
  '.m|max-width': [1, 'min(72ch, 94%)', '100%'],
  '.m|padding': [1,
    'var(--tc-space-3) var(--tc-space-4)',
    'var(--tc-space-3)'],
  '.m|transition': [3,
    'border-color var(--tc-motion-badge)', 'none'],
  '.room.on|box-shadow': [4,
    'inset var(--tc-space-1) 0 0 var(--tc-accent)',
    'none'],
  '.room|transition': [3,
    'background-color var(--tc-motion-badge), ' +
      'border-color var(--tc-motion-badge)', 'none'],
  '.tc-app-header__sub|color': [2,
    'var(--tc-text-muted)', 'var(--tc-text)'],
  '.tc-msg--owner .tc-msg__body|font-size': [1,
    'var(--tc-font-size-lg)',
    'calc(var(--tc-font-size-md) + 1px)'],
  '.tc-msg__id|color': [2, 'var(--tc-text-muted)',
    'var(--tc-text)'],
  'header|box-shadow': [4, 'var(--tc-shadow-card)',
    'none'],
  'header|padding': [1,
    'var(--tc-space-3) var(--tc-space-6)',
    'var(--tc-space-3) var(--tc-space-4)'],
  'main|gap': [1, 'var(--tc-space-4)',
    'var(--tc-space-3)'],
  'main|grid-template-columns': [1,
    'var(--tc-sidebar-w) minmax(0, 1fr) 300px',
    'minmax(0, 1fr)'],
  'main|padding': [1,
    'var(--tc-space-4) var(--tc-space-6) ' +
      'var(--tc-space-6)', 'var(--tc-space-3)'],
}), 'proof revisit transitions drifted');

// Revisit census per conditional layer and
// switch-off count: 5 transitions land on
// none, 11 move to another live value.
const census = [1, 2, 3, 4].map(layer =>
  revisited.filter(([, hits]) =>
    hits[1][0] === layer).length);
assert(JSON.stringify(census) ===
  JSON.stringify([8, 3, 2, 3]),
  'proof per-layer revisit census drifted');
assert(revisited.filter(([, hits]) =>
  hits[1][1] === 'none').length === 5,
  'proof switch-off revisit count drifted');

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

console.log('page-proof-main-design47-ok');
