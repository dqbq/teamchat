'use strict';
/* PAGE proof-piece token-family guard (design-42,
   leader permission 16:43, opinion posted room 2,
   owner #1566 verdict gate): PROOF ONLY -- premium
   design verdict pending, so no live look change:
   no PAGE edit, no staged proof-main.css edit.
   Distinct from design-41 (value shape), design-40
   (block grouping), design-39 (selector), design-38
   (literals), design-37 (vocabulary) and design-25
   (token closure -- referenced tokens defined):
   this pins WHICH token families the judged piece
   draws on, how hard each token is reused, and
   that no family leaks into a property it does not
   own. 75 var() references over 26 --tc-* tokens:
   spacing and paint 26 each, type 11, radius 4,
   shadow/motion 3 each, layout 2, so a new family
   cannot enter unseen. Reuse peaks at --tc-space-3
   (11); eight singletons are named one-offs (page
   ground, focus ring, brand face/size, sidebar,
   tap target, owner rail, body top margin).
   Token-only, no raw hex/emoji, composer untouched
   (ui lane). Static guard; CI judge, no local build. */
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

// Every var() is a bare --tc-* reference: none
// hides behind a fallback or foreign namespace.
const refs = decls.flatMap(([prop, value]) =>
  [...value.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)]
    .map(m => [prop, m[1]]));
assert(refs.length === 75 &&
  decls.reduce((sum, [, v]) =>
    sum + (v.match(/var\(/g) || []).length, 0) === 75,
  'proof token reference count drifted: ' + refs.length);

// (1) exact token set in its seven families; a
//     token outside this table is a new design
//     input and must be judged, not slipped in.
const FAMILY = {
  '--tc-space-1': 'space', '--tc-space-2': 'space',
  '--tc-space-3': 'space', '--tc-space-4': 'space',
  '--tc-space-6': 'space',
  '--tc-bg': 'paint', '--tc-surface': 'paint',
  '--tc-surface-raised': 'paint', '--tc-border': 'paint',
  '--tc-text': 'paint', '--tc-text-muted': 'paint',
  '--tc-accent': 'paint', '--tc-owner-accent': 'paint',
  '--tc-order-accent': 'paint', '--tc-focus-ring': 'paint',
  '--tc-font-sans': 'type', '--tc-font-size-sm': 'type',
  '--tc-font-size-md': 'type', '--tc-font-size-lg': 'type',
  '--tc-font-size-xl': 'type',
  '--tc-radius-md': 'radius', '--tc-radius-lg': 'radius',
  '--tc-shadow-card': 'shadow',
  '--tc-motion-badge': 'motion',
  '--tc-sidebar-w': 'layout', '--tc-tap-min': 'layout'
};
assert(JSON.stringify([...new Set(refs.map(([, t]) => t))].sort()) ===
  JSON.stringify(Object.keys(FAMILY).sort()),
  'proof token set drifted from the judged 26');

// (2) family spend census, exact: space and
//     paint dominate; motion/shadow stay garnish.
const spend = {};
for (const [, token] of refs) {
  const fam = FAMILY[token];
  spend[fam] = spend[fam] || { refs: 0, tokens: new Set() };
  spend[fam].refs += 1;
  spend[fam].tokens.add(token);
}
for (const [fam, want] of Object.entries({
  space: [26, 5], paint: [26, 10], type: [11, 5],
  radius: [4, 2], shadow: [3, 1], motion: [3, 1],
  layout: [2, 2]
})) {
  assert(spend[fam] && spend[fam].refs === want[0] &&
    spend[fam].tokens.size === want[1],
    'proof ' + fam + ' token spend drifted: ' +
      (spend[fam] ? spend[fam].refs + '/' +
        spend[fam].tokens.size : 'absent'));
}
assert(Object.keys(spend).length === 7,
  'proof token family count drifted');

// (3) reuse profile: exact histogram, singletons
//     named, workhorses capped.
const uses = {};
for (const [, token] of refs) uses[token] = (uses[token] || 0) + 1;
const histogram = {};
for (const n of Object.values(uses)) {
  histogram[n] = (histogram[n] || 0) + 1;
}
assert(JSON.stringify(histogram) === JSON.stringify(
  { 1: 8, 2: 5, 3: 7, 4: 2, 5: 2, 7: 1, 11: 1 }),
  'proof token reuse histogram drifted: ' +
    JSON.stringify(histogram));
assert(JSON.stringify(Object.keys(uses)
    .filter(t => uses[t] === 1).sort()) ===
  JSON.stringify(['--tc-bg', '--tc-focus-ring',
    '--tc-font-sans', '--tc-font-size-xl',
    '--tc-owner-accent', '--tc-sidebar-w',
    '--tc-space-2', '--tc-tap-min']),
  'proof singleton token set drifted');
assert(uses['--tc-space-3'] === 11 &&
  uses['--tc-space-4'] === 7 &&
  Math.max(...Object.values(uses)) === 11,
  'proof token workhorses drifted');

// (4) tokens per declaration: 39 literal-only,
//     56 one-token, 8 two-token, sole three-token
//     value the main padding -- no token stacks.
const perDecl = decls.map(([, value]) =>
  (value.match(/var\(/g) || []).length);
const declCensus = [0, 0, 0, 0];
for (const n of perDecl) declCensus[n] += 1;
assert(JSON.stringify(declCensus) ===
  JSON.stringify([39, 56, 8, 1]),
  'proof tokens-per-declaration census drifted: ' +
    JSON.stringify(declCensus));
assert(decls[perDecl.indexOf(3)][0] === 'padding' &&
  decls[perDecl.indexOf(3)][1] ===
    'var(--tc-space-4) var(--tc-space-6) var(--tc-space-6)',
  'proof sole three-token value must be main padding');
const twoToken = decls.filter((_, i) => perDecl[i] === 2)
  .map(([prop]) => prop).sort();
assert(JSON.stringify(twoToken) === JSON.stringify(
  ['border-inline-start', 'border-inline-start',
   'box-shadow', 'padding', 'padding', 'padding',
   'padding', 'transition']),
  'proof two-token declaration set drifted');

// (5) family confinement: each family spends only
//     in properties it owns; a leak is a category
//     error the owner never approved.
const HOMES = {
  space: ['padding', 'margin', 'margin-top', 'gap',
    'scroll-padding-block', 'border-inline-start',
    'box-shadow'],
  paint: ['background', 'color', 'border',
    'border-bottom', 'border-color',
    'border-inline-start', 'box-shadow', 'outline'],
  type: ['font-family', 'font-size'],
  radius: ['border-radius'],
  shadow: ['box-shadow'],
  motion: ['transition'],
  layout: ['grid-template-columns', 'min-height']
};
for (const [prop, token] of refs) {
  assert(HOMES[FAMILY[token]].includes(prop),
    'proof ' + FAMILY[token] + ' token ' + token +
      ' leaked into ' + prop);
}
// Layout singletons keep their exact homes.
assert(refs.filter(([, t]) => t === '--tc-sidebar-w')
    .every(([prop]) => prop === 'grid-template-columns') &&
  refs.filter(([, t]) => t === '--tc-tap-min')
    .every(([prop]) => prop === 'min-height'),
  'proof layout tokens left their homes');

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

console.log('page-proof-main-design42-ok');
