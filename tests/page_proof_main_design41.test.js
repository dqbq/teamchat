'use strict';
/* PAGE proof-piece value-shape guard
   (design-41, leader #2405, opinion #2418,
   owner #1566 verdict gate): PROOF ONLY --
   premium design verdict pending, so no live
   look change: no PAGE edit, no staged
   proof-main.css edit. Distinct from design-40
   (declaration-block grouping), design-39
   (selector/specificity), design-38 (literal
   values) and design-37 (declaration
   vocabulary): this guard pins the SHAPE of
   each judged value -- how many top-level
   components it stacks, where commas may list,
   and how deep functions may nest. 84 of the
   104 declarations are a single component;
   only 20 stack components, only under nine
   named properties, and the widest value is
   the five-part inset room rail. Commas are
   exactly four -- the two grid minmax()
   guards, the message measure and the
   two-track room transition, the sole
   top-level list -- so no value can quietly
   grow a shadow stack, a font list or a
   second paint layer unseen. Parenthesis
   depth is capped at the calc(var()) nudge.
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
const decls = [...bare.matchAll(/\{([^{}]*)\}/g)]
  .flatMap(([, body]) => body.split(';'))
  .map(decl => decl.trim()).filter(Boolean)
  .map(decl => {
    const at = decl.indexOf(':');
    return [decl.slice(0, at).trim(),
      decl.slice(at + 1).trim().replace(/\s+/g, ' ')];
  });
assert(decls.length === 104,
  'proof declaration count drifted: ' + decls.length);

// Top-level components: whitespace inside a
// function never splits a component, so
// minmax(0, 1fr) and calc(var(--x) + 1px)
// each count as the one component they are.
const components = value => {
  const parts = [];
  let depth = 0;
  let current = '';
  for (const ch of value) {
    if (ch === '(') depth += 1;
    if (ch === ')') depth -= 1;
    if (ch === ' ' && depth === 0) {
      if (current) parts.push(current);
      current = '';
    } else {
      current += ch;
    }
  }
  if (current) parts.push(current);
  return parts;
};
const arity = decls.map(([, value]) => components(value).length);

// (1) exact arity census: 84 single-component
//     values carry the proof; stacking is the
//     exception (5/13/1/1), never a habit, and
//     nothing stacks past the inset rail's five.
const census = [0, 0, 0, 0, 0];
for (const n of arity) census[n - 1] += 1;
assert(JSON.stringify(census) ===
  JSON.stringify([84, 5, 13, 1, 1]),
  'proof value arity census drifted: ' +
    JSON.stringify(census));
assert(decls[arity.indexOf(5)][0] === 'box-shadow' &&
  decls[arity.indexOf(5)][1].startsWith('inset '),
  'proof widest value must be the inset room rail');
assert(decls[arity.indexOf(4)][0] === 'transition',
  'proof four-component value must be the room transition');

// (2) stacking is confined to nine properties,
//     each with its exact arity profile: border
//     kin and outline always the width/style/
//     colour triple, padding at most three,
//     every other judged property single-valued
//     in every rule that sets it.
const multi = decls.filter((_, i) => arity[i] > 1);
assert(multi.length === 20,
  'proof multi-component count drifted: ' + multi.length);
assert(JSON.stringify([...new Set(multi.map(([p]) => p))].sort()) ===
  JSON.stringify(['border', 'border-bottom',
    'border-inline-start', 'box-shadow',
    'grid-template-columns', 'margin', 'outline',
    'padding', 'transition']),
  'proof stacking property set drifted');
const profile = prop => decls
  .filter(([p]) => p === prop)
  .map(([, value]) => components(value).length)
  .sort((a, b) => a - b);
for (const [prop, want] of Object.entries({
  border: [3, 3, 3, 3],
  'border-bottom': [3],
  'border-inline-start': [3, 3, 3],
  outline: [3, 3],
  padding: [1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3],
  margin: [1, 3],
  'grid-template-columns': [1, 3],
  transition: [1, 2, 4],
  'box-shadow': [1, 1, 1, 1, 1, 5]
})) {
  assert(JSON.stringify(profile(prop)) ===
    JSON.stringify(want),
    'proof ' + prop + ' arity profile drifted: ' +
      JSON.stringify(profile(prop)));
}

// (3) commas list almost nothing: exactly four
//     in all values, one per comma-bearing
//     declaration, and only the room transition
//     lists at top level -- the rest sit inside
//     min()/minmax(). No trailing or leading
//     comma can smuggle an empty list entry.
const commaDecls = decls.filter(([, v]) => v.includes(','));
assert(decls.reduce((sum, [, v]) =>
    sum + (v.match(/,/g) || []).length, 0) === 4 &&
  commaDecls.length === 4 &&
  commaDecls.every(([, v]) =>
    (v.match(/,/g) || []).length === 1 &&
    !v.startsWith(',') && !v.endsWith(',')),
  'proof value comma census drifted');
assert(JSON.stringify(commaDecls.map(([p]) => p).sort()) ===
  JSON.stringify(['grid-template-columns',
    'grid-template-columns', 'max-width', 'transition']),
  'proof comma-bearing properties drifted');
const topCommas = decls.map(([, value]) => {
  let depth = 0;
  let found = 0;
  for (const ch of value) {
    if (ch === '(') depth += 1;
    if (ch === ')') depth -= 1;
    if (ch === ',' && depth === 0) found += 1;
  }
  return found;
});
assert(topCommas.reduce((a, b) => a + b, 0) === 1 &&
  decls[topCommas.indexOf(1)][0] === 'transition',
  'proof sole top-level list must be the room transition');

// (4) function nesting is shallow and balanced:
//     82 parenthesis pairs, depth census exact
//     (37 flat / 63 depth-1 / 4 depth-2), and
//     every depth-2 value is a font-size calc()
//     nudge -- no function wraps a function
//     anywhere else in the judged piece.
const depths = decls.map(([, value]) => {
  let depth = 0;
  let deepest = 0;
  for (const ch of value) {
    if (ch === '(') depth += 1;
    if (ch === ')') depth -= 1;
    assert(depth >= 0,
      'proof value closes an unopened function: ' + value);
    deepest = Math.max(deepest, depth);
  }
  assert(depth === 0,
    'proof value leaves a function unclosed: ' + value);
  return deepest;
});
const depthCensus = [0, 0, 0];
for (const d of depths) depthCensus[d] += 1;
assert(JSON.stringify(depthCensus) ===
  JSON.stringify([37, 63, 4]),
  'proof parenthesis depth census drifted: ' +
    JSON.stringify(depthCensus));
assert(decls.reduce((sum, [, v]) =>
    sum + (v.match(/\(/g) || []).length, 0) === 82,
  'proof parenthesis pair count drifted');
assert(decls.filter((_, i) => depths[i] === 2)
    .every(([prop, value]) => prop === 'font-size' &&
      value.startsWith('calc(var(')),
  'proof depth-2 values must be font-size calc nudges');

// (5) no other value surface: no string, slash
//     (font shorthand / grid line), bracket or
//     nesting ampersand enters a judged value.
for (const [, value] of decls) {
  assert(!/["'\/\[\]&*]/.test(value),
    'proof value surface widened: ' + value);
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

console.log('page-proof-main-design41-ok');
