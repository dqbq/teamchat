'use strict';
/* PAGE proof-piece declaration-block guard
   (design-40, leader #2365, opinion #2382,
   owner #1566 verdict gate): PROOF ONLY --
   premium design verdict pending, so no live
   look change: no PAGE edit, no staged
   proof-main.css edit. Distinct from design-39
   (selector/specificity), design-38 (literal
   values) and design-37 (declaration
   vocabulary): this guard pins how the judged
   declarations are GROUPED into rule blocks.
   The 35 blocks carry an exact source-order
   shape -- 104 declarations, no empty rule,
   13 single-declaration state/rail rules, the
   widest block the 9-declaration message card
   -- so no rule can quietly grow into a second
   component or shed its paint into a neighbour
   unseen. Inside a block nothing is dead: no
   property repeats (a repeated property makes
   the first declaration a lie the owner never
   sees rendered), every declaration is
   semicolon-terminated, and no shorthand sits
   beside a longhand it resets (border beside
   border-color, margin beside margin-top,
   outline beside outline-color, and kin), so
   no declaration silently overrides another
   in the same breath. Cross-rule state
   overrides stay legal; within-block shadowing
   does not. Token-only, no raw hex/emoji,
   composer untouched (ui lane). Static guard;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');
// Innermost blocks only, so @media preludes are
// never read as rule blocks.
const blocks = [...bare.matchAll(/\{([^{}]*)\}/g)]
  .map(([, body]) => body);
assert(blocks.length === 35,
  'proof rule block count drifted: ' + blocks.length);
const parsed = blocks.map(body => body.split(';')
  .map(decl => decl.trim()).filter(Boolean)
  .map(decl => decl.slice(0, decl.indexOf(':')).trim()));

// (1) exact block shape in source order: the
//     grouping the owner is judging, rule by
//     rule. No empty rule, no mega-rule; the
//     message card alone reaches 9, and the 13
//     one-declaration blocks are the state and
//     rail touches (hover, order rail, forced
//     colours), never a component in disguise.
const shape = parsed.map(props => props.length);
assert(JSON.stringify(shape) === JSON.stringify(
  [5, 7, 4, 2, 4, 5, 6, 6, 7, 1, 4, 3, 9, 1, 2,
   3, 3, 1, 5, 2, 1, 4, 1, 1, 3, 1, 2, 1, 1, 1,
   2, 3, 1, 1, 1]),
  'proof block shape drifted: ' + JSON.stringify(shape));
assert(shape.reduce((a, b) => a + b, 0) === 104 &&
  Math.min(...shape) === 1 && Math.max(...shape) === 9 &&
  shape.filter(n => n === 1).length === 13 &&
  shape.indexOf(9) === 12,
  'proof block census drifted');

// (2) nothing dead inside a block: no property
//     repeats within one rule, and every
//     declaration is semicolon-terminated, so
//     the declaration count always equals the
//     semicolon count -- a missing terminator
//     cannot merge two declarations into one
//     invalid line the browser drops whole.
blocks.forEach((body, i) => {
  assert(body.trim().endsWith(';'),
    'proof block ' + i + ' must end terminated');
  assert((body.match(/;/g) || []).length === shape[i],
    'proof block ' + i + ' terminator count drifted');
  assert(new Set(parsed[i]).size === parsed[i].length,
    'proof block ' + i + ' repeats a property: ' +
      parsed[i].join(','));
});

// (3) no shorthand beside a longhand it resets
//     in the same block: whichever came second
//     would silently win and the first would be
//     dead paint. border-radius and
//     outline-offset are deliberately absent --
//     neither shorthand resets them, and the
//     focus ring pairs outline with its offset.
const resets = {
  background: ['background-color', 'background-image',
    'background-position', 'background-size',
    'background-repeat', 'background-attachment',
    'background-clip', 'background-origin'],
  border: ['border-width', 'border-style',
    'border-color', 'border-top', 'border-right',
    'border-bottom', 'border-left', 'border-inline',
    'border-block', 'border-inline-start',
    'border-inline-end', 'border-block-start',
    'border-block-end'],
  'border-bottom': ['border-bottom-width',
    'border-bottom-style', 'border-bottom-color'],
  'border-inline-start': ['border-inline-start-width',
    'border-inline-start-style',
    'border-inline-start-color'],
  margin: ['margin-top', 'margin-right',
    'margin-bottom', 'margin-left', 'margin-inline',
    'margin-block', 'margin-inline-start',
    'margin-inline-end', 'margin-block-start',
    'margin-block-end'],
  padding: ['padding-top', 'padding-right',
    'padding-bottom', 'padding-left', 'padding-inline',
    'padding-block', 'padding-inline-start',
    'padding-inline-end', 'padding-block-start',
    'padding-block-end'],
  outline: ['outline-width', 'outline-style',
    'outline-color'],
  transition: ['transition-property',
    'transition-duration', 'transition-timing-function',
    'transition-delay'],
  font: ['font-family', 'font-size', 'font-weight',
    'font-style', 'line-height'],
  gap: ['row-gap', 'column-gap'],
  overflow: ['overflow-x', 'overflow-y'],
  inset: ['top', 'right', 'bottom', 'left']
};
for (const props of parsed) {
  for (const prop of props) {
    for (const longhand of resets[prop] || []) {
      assert(!props.includes(longhand),
        'proof shorthand ' + prop + ' shadows ' +
          longhand + ' in one block');
    }
  }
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

console.log('page-proof-main-design40-ok');
