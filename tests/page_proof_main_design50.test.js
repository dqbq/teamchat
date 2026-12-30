'use strict';
/* PAGE proof-piece declaration value-form
   guard (design-50, owner #1566 verdict
   gate): PROOF ONLY -- premium design
   verdict pending, so no live look change:
   no PAGE edit, no staged proof-main.css
   edit. Distinct from design-46 (which
   selector-property pairs exist), design-47
   (revisit values vs base), design-48
   (which selectors share one rule) and
   design-49 (which declarations repeat):
   none pin the FORM of each value. The
   proof piece is sold as token-only, yet
   only 65 of its 104 declarations carry a
   token at all -- 43 are a bare var(), 4
   are calc() around a token, 18 mix tokens
   with literal geometry -- while 12 are
   bare keywords and 27 are literal-only.
   Replacing a var() with a literal copy of
   its current value keeps today's render
   identical while forking the judged look
   from the token registry, so the form
   census itself is pinned. Composer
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

// Every declaration as [layer, property, value],
// whitespace-normalised, in source order.
const decls = [];
let ruleIndex = 0;
layers.forEach(([, body], layer) => {
  for (const rule of body.matchAll(/([^{}]+)\{([^{}]*)\}/g)) {
    for (const part of rule[2].split(';')) {
      if (!part.includes(':')) continue;
      const at = part.indexOf(':');
      decls.push([layer, part.slice(0, at).trim(),
        part.slice(at + 1).trim().replace(/\s+/g, ' ')]);
    }
    ruleIndex += 1;
  }
});
assert(ruleIndex === 35, 'proof rule count drifted: ' + ruleIndex);
assert(decls.length === 104,
  'proof declaration count drifted: ' + decls.length);

// Value form: a bare token, a calc() around a
// token, tokens mixed with literal geometry, a
// bare keyword (incl. system colours), or a
// literal-only value. Order matters: calc and
// composite both carry var(), so they are
// claimed before the keyword/literal fallthrough.
function form(value) {
  if (/^var\(--[\w-]+\)$/.test(value)) return 'pure-var';
  if (value.includes('calc(')) return 'calc';
  if (value.includes('var(')) return 'var-composite';
  if (/^[A-Za-z-]+$/.test(value)) return 'keyword';
  return 'literal';
}
const FORMS = ['pure-var', 'calc', 'var-composite', 'keyword', 'literal'];
function census(rows) {
  return FORMS.map(name =>
    rows.filter(([, , value]) => form(value) === name).length);
}
assert(JSON.stringify(census(decls)) ===
  JSON.stringify([43, 4, 18, 12, 27]),
  'proof declaration value-form census drifted');
assert(decls.filter(([, , value]) => value.includes('var(')).length === 65,
  'proof token-bearing declaration count drifted');

// Per-layer form: the base layer holds nearly
// all literal geometry (23 of 27); narrow stays
// mostly token-driven; contrast is one bare
// token, reduced-motion one bare keyword, and
// forced-colors carries no token at all -- it
// hands paint to system colours by design, so
// a var() appearing there would fight the OS
// palette the owner never judged.
const perLayer = [0, 1, 2, 3, 4].map(layer =>
  census(decls.filter(([at]) => at === layer)));
assert(JSON.stringify(perLayer) === JSON.stringify([
  [38, 3, 17, 5, 23],
  [4, 1, 1, 0, 2],
  [1, 0, 0, 0, 0],
  [0, 0, 0, 1, 0],
  [0, 0, 0, 6, 2],
]), 'proof per-layer value-form census drifted');

// Token references: 75 var() uses over 26
// distinct --tc- tokens. Space-3 is the most
// spent token (11 uses), space-4 next (7);
// eight tokens are spent exactly once, so
// renaming or dropping one silently unpaints
// its sole site. No token outside the --tc-
// registry may appear.
const refs = [...staged.matchAll(/var\((--[\w-]+)\)/g)]
  .map(([, token]) => token);
assert(refs.length === 75, 'proof token reference count drifted');
assert(refs.every(token => token.startsWith('--tc-')),
  'proof piece references a non-registry token');
const spent = new Map();
for (const token of refs) {
  spent.set(token, (spent.get(token) || 0) + 1);
}
assert(spent.size === 26, 'proof distinct token count drifted');
assert(spent.get('--tc-space-3') === 11 &&
  spent.get('--tc-space-4') === 7,
  'proof most-spent tokens drifted');
assert(JSON.stringify([...spent].filter(([, n]) => n === 1)
  .map(([token]) => token).sort()) === JSON.stringify([
  '--tc-bg', '--tc-focus-ring', '--tc-font-sans',
  '--tc-font-size-xl', '--tc-owner-accent',
  '--tc-sidebar-w', '--tc-space-2', '--tc-tap-min',
]), 'proof single-use token set drifted');

// The calc form is type-only: md+1px thrice
// (room, message, narrow owner body) and
// lg+1px once (room title), always font-size.
// A calc() anywhere else would be unjudged
// arithmetic geometry.
const calcs = decls.filter(([, , value]) => form(value) === 'calc');
assert(calcs.every(([, prop]) => prop === 'font-size'),
  'proof calc() escaped font-size');
const calcValues = new Map();
for (const [, , value] of calcs) {
  calcValues.set(value, (calcValues.get(value) || 0) + 1);
}
assert(JSON.stringify([...calcValues].sort()) === JSON.stringify([
  ['calc(var(--tc-font-size-lg) + 1px)', 1],
  ['calc(var(--tc-font-size-md) + 1px)', 3],
]), 'proof calc value set drifted');

// Keyword form, exact: none is the switch-off
// (reduced-motion transition, forced-colors
// shadows), CanvasText/Highlight are the
// forced-colors system colours, and the base
// layer keeps only sticky/uppercase/none/
// tabular-nums/stretch. Literal form: 23 unique
// values over 27 declarations, the four repeats
// (1.55, 0, 700, 100%) each exactly twice --
// a new literal must be judged, not slipped in
// as a token copy.
function valueCounts(name) {
  const counts = new Map();
  for (const [, , value] of decls) {
    if (form(value) === name) {
      counts.set(value, (counts.get(value) || 0) + 1);
    }
  }
  return counts;
}
assert(JSON.stringify([...valueCounts('keyword')].sort()) ===
  JSON.stringify([
    ['CanvasText', 2], ['Highlight', 2], ['none', 4],
    ['sticky', 1], ['stretch', 1], ['tabular-nums', 1],
    ['uppercase', 1],
  ]), 'proof keyword value set drifted');
const literals = valueCounts('literal');
assert(literals.size === 23,
  'proof unique literal value count drifted');
assert(JSON.stringify([...literals].filter(([, n]) => n > 1).sort()) ===
  JSON.stringify([['0', 2], ['1.55', 2], ['100%', 2], ['700', 2]]),
  'proof repeated literal value set drifted');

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

console.log('page-proof-main-design50-ok');
