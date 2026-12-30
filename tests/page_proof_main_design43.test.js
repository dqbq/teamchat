'use strict';
/* PAGE proof-piece token layer-spend guard
   (design-43, leader permission #2484, opinion
   posted upgrade-lab, owner #1566 verdict gate):
   PROOF ONLY -- premium design verdict pending,
   so no live look change: no PAGE edit, no
   staged proof-main.css edit. Distinct from
   design-42 (token families/reuse overall),
   design-41 (value shape), design-40 (block
   grouping), design-39 (selector), design-38
   (literals), design-37 (vocabulary), design-36
   (conditional-layer inventory) and design-25
   (token closure): this pins WHERE the 75 token
   references are spent across the five @media
   layers. The base screen layer carries 67 refs
   and the whole 26-token vocabulary; the narrow
   layer re-spends 7 refs on only 3 tokens it
   already saw (spacing + one type step, never
   paint), so reflow cannot repaint; contrast
   spends its sole ref promoting muted text to
   --tc-text; reduced-motion and forced-colors
   spend zero tokens -- motion is killed outright
   and the OS palette (CanvasText/Highlight)
   wins unmediated. No token may debut outside
   the base layer unseen by the owner. Token-
   only, no raw hex/emoji, composer untouched
   (ui lane). Static guard; CI judge, no local
   build. */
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

const spend = layers.map(([, body]) => {
  const decls = [...body.matchAll(/\{([^{}]*)\}/g)]
    .flatMap(([, inner]) => inner.split(';'))
    .map(decl => decl.trim()).filter(Boolean);
  const refs = [...body.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)]
    .map(m => m[1]);
  assert(refs.length ===
    (body.match(/var\(/g) || []).length,
    'proof layer hides a foreign var() reference');
  return { decls: decls.length, refs };
});

// (1) exact per-layer census: declarations and
//     token references, summing to the judged
//     104 / 75. A token moved between layers is
//     a conditional-behaviour change, not a wash.
assert(JSON.stringify(spend.map(s => s.decls)) ===
  JSON.stringify([86, 8, 1, 1, 8]),
  'proof per-layer declaration census drifted');
assert(JSON.stringify(spend.map(s => s.refs.length)) ===
  JSON.stringify([67, 7, 1, 0, 0]),
  'proof per-layer token spend drifted: ' +
    JSON.stringify(spend.map(s => s.refs.length)));

// (2) the base layer owns the whole vocabulary:
//     all 26 tokens debut there, so the owner
//     judges every design input in the default
//     rendering, none only under a condition.
const baseTokens = [...new Set(spend[0].refs)].sort();
assert(baseTokens.length === 26,
  'proof base layer must carry all 26 tokens');
for (const layer of spend.slice(1)) {
  for (const token of new Set(layer.refs)) {
    assert(baseTokens.includes(token),
      'proof token debuts outside base layer: ' + token);
  }
}
assert(JSON.stringify([...new Set(
    spend.slice(1).flatMap(s => s.refs))].sort()) ===
  JSON.stringify(['--tc-font-size-md', '--tc-space-3',
    '--tc-space-4', '--tc-text']),
  'proof non-base token set drifted');

// (3) narrow layer re-spends, never repaints:
//     7 refs over 3 tokens -- space-3 five times
//     (the compact rhythm), space-4 once (header
//     inline padding), font-size-md once (owner
//     body steps down). No paint/radius/shadow/
//     motion/layout token may enter reflow.
const narrow = {};
for (const token of spend[1].refs) {
  narrow[token] = (narrow[token] || 0) + 1;
}
assert(JSON.stringify(narrow) === JSON.stringify({
  '--tc-space-3': 5, '--tc-space-4': 1,
  '--tc-font-size-md': 1
}), 'proof narrow-layer token spend drifted: ' +
  JSON.stringify(narrow));

// (4) accessibility layers stay token-lean:
//     contrast's sole reference is --tc-text
//     (muted promoted, nothing else restyled);
//     reduced-motion and forced-colors reference
//     no token at all, so neither the motion
//     token nor the paint palette can leak back
//     into a layer meant to override them.
assert(JSON.stringify(spend[2].refs) ===
  JSON.stringify(['--tc-text']),
  'proof contrast layer must spend only --tc-text');
assert(spend[3].refs.length === 0 &&
  spend[4].refs.length === 0,
  'proof reduced-motion/forced-colors must be token-free');
assert(/CanvasText/.test(layers[4][1]) &&
  /Highlight/.test(layers[4][1]),
  'proof forced-colors must speak system colours');
assert(/transition:\s*none/.test(layers[3][1]),
  'proof reduced-motion must kill transitions outright');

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

console.log('page-proof-main-design43-ok');
