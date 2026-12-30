'use strict';
/* PAGE proof-piece focus guard (design-24, leader
   #1742, opinion #1755, owner #1566 verdict gate):
   PROOF ONLY -- the premium design is not accepted
   until the owner judges. One refinement: a message
   card holding keyboard focus (its reply or quote
   action) carries a focus-ring outline offset from
   the card, staged in proof-main.css and mirrored
   once in PAGE. Outline, never a border swap, so
   the owner/order inline-start rails keep their
   meaning while focused; forced-colors hands the
   outline to Highlight. Token-only, no raw hex or
   emoji in the staged layer, composer untouched
   (ui lane). Static guard; CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// focus-within ring: staged + PAGE mirror, exactly once each
const stagedRule = '.m:focus-within {\n' +
  '    outline: 2px solid var(--tc-focus-ring);\n' +
  '    outline-offset: 2px;\n  }';
assert(staged.includes(stagedRule), 'staged focus-within rule missing');
assert(staged.split('.m:focus-within').length === 3,
  'staged focus-within must appear in screen + forced-colors only');
const pageRule =
  '.m:focus-within{outline:2px solid var(--tc-focus-ring);outline-offset:2px}';
assert(page.includes(pageRule), 'PAGE focus-within rule missing');
assert(page.split(pageRule).length === 2, 'PAGE focus-within duplicated');
assert(page.indexOf(pageRule) > page.indexOf('.m:hover{'),
  'focus-within must follow the hover rule in the proof layer');
assert(page.indexOf(pageRule) <
       page.indexOf('.tc-msg--owner{align-self:stretch'),
  'focus-within must stay inside the proof layer order');
assert(page.indexOf(pageRule) < page.indexOf('</style>'),
  'focus-within must stay inside the style block');

// rails preserved: the ring is an outline, no border recolour
assert(!/\.m:focus-within\s*\{[^}]*border/.test(staged),
  'focus-within must not touch borders (owner/order rails)');
assert(!/\.m:focus-within\{[^}]*border/.test(page),
  'PAGE focus-within must not touch borders');

// forced-colors hands the outline to Highlight, both layers
assert(staged.includes('.m:focus-within { outline-color: Highlight; }'),
  'staged forced-colors focus outline missing');
const pageForced = '.m:focus-within{outline-color:Highlight}';
assert(page.includes(pageForced), 'PAGE forced-colors focus missing');
assert(page.split(pageForced).length === 2,
  'PAGE forced-colors focus duplicated');
assert(page.indexOf(pageForced) >
       page.indexOf('@media(forced-colors:active){header,.card,.m'),
  'forced focus rule must sit in the proof forced-colors block');

// token is real: defined in tokens.css and in PAGE :root
assert(tokens.includes('--tc-focus-ring:'), 'focus token not in tokens.css');
const root = page.match(/:root\{([^}]*)\}/);
assert(root && root[1].includes('--tc-focus-ring:'),
  'focus token not defined in PAGE :root');

assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer interaction');

console.log('page-proof-main-design24-ok');
