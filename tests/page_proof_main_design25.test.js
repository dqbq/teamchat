'use strict';
/* PAGE proof-piece token-closure guard (design-25,
   leader #1801, opinion #1813, owner #1566 verdict
   gate): PROOF ONLY -- the premium design verdict is
   still pending, so this slice changes no live visual
   at all: no PAGE edit, no proof-main.css edit. It
   ships a guard artifact only, pinning invariants of
   the proof piece the owner is about to judge:
   (1) token closure -- every var(--tc-*) the staged
   proof-main.css references is defined in tokens.css
   and in the shipped PAGE :root, so the piece can
   never silently paint with a dangling token that
   falls back to inherited/initial values;
   (2) owner sovereignty is never colour alone --
   full-width stretch, space-1 rail, card shadow and
   larger body type, staged and mirrored once in
   PAGE, with the order rail on its own distinct
   token; (3) the room tap target stays on the
   --tc-tap-min token at 44px in both registries,
   the proof layer stays inside the single style
   block, and the reduced-motion / forced-colors /
   contrast-more layers stay present. Token-only, no
   raw hex or emoji in the staged layer, composer
   untouched (ui lane). Static guard; CI judge, no
   local build/test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// (1) token closure: staged references resolve in both registries
const used = [...new Set(
  [...staged.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)].map(m => m[1]))];
assert(used.length >= 20,
  'proof piece token set collapsed: ' + used.length);
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const name of used) {
  assert(tokens.includes(name + ':'),
    'proof token not defined in tokens.css: ' + name);
  assert(root[1].includes(name + ':'),
    'proof token not defined in PAGE :root: ' + name);
}

// (2) owner sovereignty is never colour alone
for (const decl of ['align-self: stretch;',
                    'max-width: 100%;',
                    'border-inline-start: var(--tc-space-1) solid ' +
                      'var(--tc-owner-accent);',
                    'box-shadow: var(--tc-shadow-card);',
                    'font-size: var(--tc-font-size-lg);']) {
  assert(staged.includes(decl),
    'staged owner sovereignty missing ' + decl);
}
const ownerRule = '.tc-msg--owner{align-self:stretch;max-width:100%;' +
  'background:var(--tc-surface);border-inline-start:var(--tc-space-1) ' +
  'solid var(--tc-owner-accent);box-shadow:var(--tc-shadow-card)}';
assert(page.includes(ownerRule), 'PAGE owner rule missing');
assert(page.split(ownerRule).length === 2, 'PAGE owner rule duplicated');
const orderRule = '.tc-msg--order{border-inline-start:var(--tc-space-1) ' +
  'solid var(--tc-order-accent)}';
assert(page.includes(orderRule), 'PAGE order rule missing');
assert(page.split(orderRule).length === 2, 'PAGE order rule duplicated');
assert(!ownerRule.includes('--tc-order-accent') &&
       !orderRule.includes('--tc-owner-accent'),
  'owner and order rails must keep distinct tokens');

// (3) tap target, single style block, accessibility layers
assert(staged.includes('.room {\n    min-height: var(--tc-tap-min);'),
  'staged room tap target must stay on the token');
assert(tokens.includes('--tc-tap-min: 44px'),
  'tokens.css tap target must stay 44px');
assert(root[1].includes('--tc-tap-min:44px'),
  'PAGE :root tap target must stay 44px');
assert(page.split('<style').length === 2,
  'PAGE must keep exactly one style block');
assert(page.indexOf(ownerRule) < page.indexOf('</style>'),
  'proof layer must stay inside the style block');
for (const layer of ['@media (prefers-reduced-motion: reduce)',
                     '@media (forced-colors: active)',
                     '@media (prefers-contrast: more)']) {
  assert(staged.split(layer).length === 2,
    'staged accessibility layer missing or duplicated: ' + layer);
}
const reduced = '@media(prefers-reduced-motion:reduce)' +
  '{.room,.m{transition:none}}';
assert(page.includes(reduced), 'PAGE reduced-motion proof rule missing');
assert(page.split(reduced).length === 2,
  'PAGE reduced-motion proof rule duplicated');

assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged),
  'proof piece must carry no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer interaction');

console.log('page-proof-main-design25-ok');
