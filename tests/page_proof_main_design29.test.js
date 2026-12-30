'use strict';
/* PAGE proof-piece cascade/scope guard (design-29,
   leader #1926, owner #1566 verdict gate): PROOF
   ONLY -- premium design verdict pending, so no
   live look change: no PAGE edit, no staged
   proof-main.css edit. Distinct from design-23
   (contrast), design-24 (focus), design-25 (token
   closure), design-26 (scale), design-27 (layout/
   motion/elevation) and design-28 (hierarchy/
   affordance): this guard pins how the proof wins
   -- by cascade order as the final screen layer,
   never by force. No !important, no universal
   selector, #log the only ID selector, no selector
   deeper than two compounds, an explicit selector
   allowlist so the proof cannot silently spread
   to new surfaces before the owner verdict, media
   layers in screen -> narrow -> contrast -> motion
   -> forced-colors order in both staged CSS and
   shipped PAGE, and no print rules (print keeps
   its own layer). Token-only, no raw hex/emoji,
   composer untouched (ui lane). Static guard; CI
   judge, no local build/test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// (1) wins by order, never by force
assert(!staged.includes('!important'),
  'proof must not use !important; cascade order only');
const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');
assert(!/(^|[\s,{])\*/.test(bare),
  'proof must not use the universal selector');
assert(!/@media[^{]*\bprint\b/.test(bare),
  'proof is screen-only; print keeps its own layer');
assert(!/@import|url\(/.test(bare),
  'proof must not import or fetch anything');

// (2) selector allowlist: no silent spread pre-verdict.
//     Every rule selector (media preludes excluded)
//     must be listed; adding a surface is a verdict-
//     gated change, not a drive-by.
const ALLOW = new Set([
  'body', 'header', 'main', '#log', '.card', '.card h3',
  '.card .tc-room-header__title', '.room', '.room:hover',
  '.room.on', '.m', '.m:hover', '.m:focus-within',
  '.tc-app-header__title', '.tc-app-header__sub',
  '.tc-msg__agent', '.tc-msg__id', '.m .tc-msg__body',
  '.tc-msg--owner', '.tc-msg--owner .tc-msg__body',
  '.tc-msg--order', '.item, .tc-order-card',
  '.tc-order-card', '.card h3, .tc-app-header__sub, .tc-msg__id',
  '.room, .m', 'header, .card, .m, .item, .tc-order-card',
  '.tc-msg--owner', '.tc-msg--order',
]);
const selectors = [...bare.matchAll(/([^{}]+)\{/g)]
  .map(m => m[1].trim().replace(/\s+/g, ' '))
  .filter(s => s && !s.startsWith('@media'));
assert(selectors.length >= 25,
  'proof rule count collapsed: ' + selectors.length);
for (const sel of selectors) {
  assert(ALLOW.has(sel), 'proof selector not allowlisted: ' + sel);
  // specificity ceiling: at most two compounds per
  // comma part, so later layers can still override
  for (const part of sel.split(',')) {
    assert(part.trim().split(/\s+/).length <= 2,
      'proof selector too deep: ' + part);
  }
  // #log is the only ID the proof may target
  for (const id of sel.match(/#[\w-]+/g) || []) {
    assert(id === '#log', 'proof ID selector not #log: ' + id);
  }
}

// (3) media layer order, staged and PAGE mirror:
//     screen, narrow screen, contrast, reduced
//     motion, forced-colors last (system wins)
const stagedMedia = ['@media screen {',
  '@media screen and (max-width: 900px) {',
  '@media (prefers-contrast: more) {',
  '@media (prefers-reduced-motion: reduce) {',
  '@media (forced-colors: active) {'];
const pageMedia = ['@media screen{body{background:var(--tc-bg)',
  '@media screen and (max-width:900px){header{' +
  'padding:var(--tc-space-3) var(--tc-space-4)}',
  '@media(prefers-contrast:more){.card h3',
  '@media(prefers-reduced-motion:reduce){.room,.m{transition:none}}',
  '@media(forced-colors:active){header,.card,.m'];
for (const [text, layers, label] of
     [[staged, stagedMedia, 'staged'], [page, pageMedia, 'PAGE']]) {
  let prev = -1;
  for (const layer of layers) {
    const at = text.indexOf(layer, label === 'PAGE' ? prev + 1 : 0);
    assert(at > prev, label + ' media layer out of order: ' + layer);
    prev = at;
  }
}
// proof is the final layer: forced-colors block ends
// the style element, nothing cascades after it
const forcedAt = page.indexOf(pageMedia[4]);
const styleEnd = page.indexOf('</style>', forcedAt);
assert(styleEnd > forcedAt && styleEnd - forcedAt < 600,
  'proof forced-colors layer must close the PAGE style block');
assert(!page.slice(forcedAt, styleEnd).includes('@media',
  forcedAt + 1 - forcedAt) ||
  page.indexOf('@media', forcedAt + 1) > styleEnd,
  'no media layer may follow proof forced-colors');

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

console.log('page-proof-main-design29-ok');
