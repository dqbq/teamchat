'use strict';
/* PAGE proof-piece conditional-layer guard
   (design-36, leader #2199, opinion #2202/#2213,
   owner #1566 verdict gate): PROOF ONLY --
   premium design verdict pending, so no live
   look change: no PAGE edit, no staged
   proof-main.css edit. Distinct from design-35
   (focus/hover affordances) and design-30
   (reflow/direction): this guard pins the whole
   conditional layer the owner is judging --
   exactly five @media layers, in cascade order:
   screen base, the one narrow breakpoint,
   prefers-contrast, reduced-motion, and
   forced-colors last so system colours win.
   No print layer (the proof never restyles
   paper), no colour-scheme fork (dark-first,
   light stays staged), no hover/pointer/
   orientation query can fork the look by input
   device, and no other at-rule (@supports,
   @container, @layer, @keyframes, @import,
   @font-face, @page) can smuggle a condition
   past this inventory. The contrast layer
   promotes only the three muted metadata
   selectors to full text colour -- it may not
   repaint surfaces, rails or signal tokens.
   Token-only, no raw hex/emoji, composer
   untouched (ui lane). Static guard; CI judge,
   no local build/test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');

// (1) exactly five @media layers, in order, and
//     no other at-rule anywhere in the proof.
const media = [...bare.matchAll(/@media\s+([^{]+)\{/g)]
  .map(([, query]) => query.trim().replace(/\s+/g, ' '));
assert(JSON.stringify(media) === JSON.stringify([
  'screen',
  'screen and (max-width: 900px)',
  '(prefers-contrast: more)',
  '(prefers-reduced-motion: reduce)',
  '(forced-colors: active)']),
  'proof @media inventory drifted: ' + media.join(' | '));
const atRules = [...bare.matchAll(/@([a-z-]+)/g)].map(([, name]) => name);
assert(atRules.length === 5 && atRules.every(name => name === 'media'),
  'proof must carry @media only, no other at-rule: ' + atRules.join(','));

// (2) no fork by medium, scheme or input device:
//     print, colour-scheme, hover/pointer,
//     orientation and aspect queries are absent,
//     and 900px is the single width breakpoint
//     (no min-width ladder, no second breakpoint).
for (const fork of ['print', 'prefers-color-scheme', '(hover',
    '(pointer', 'orientation', 'aspect-ratio', 'min-width',
    'prefers-reduced-transparency', 'prefers-reduced-data',
    'scripting', 'update:', 'inverted-colors']) {
  assert(!bare.includes(fork),
    'proof must not fork on ' + fork);
}
assert(JSON.stringify(
    [...bare.matchAll(/@media[^{]*max-width:\s*([0-9]+px)/g)]
    .map(([, width]) => width)) === JSON.stringify(['900px']),
  'proof must keep exactly one width breakpoint: 900px');
// both screen layers are screen-scoped, so the
// base look itself never reaches print.
assert(media.filter(query => query.startsWith('screen')).length === 2,
  'base and narrow layers must stay screen-scoped');

// (3) cascade order is the contract: narrow
//     refines base, contrast refines muted text,
//     reduced-motion stills transitions, and
//     forced-colors comes last so Highlight and
//     CanvasText outrank every earlier layer.
const at = query => bare.indexOf('@media ' + query);
assert(at('screen {') < at('screen and (max-width: 900px)') &&
  at('screen and (max-width: 900px)') <
    at('(prefers-contrast: more)') &&
  at('(prefers-contrast: more)') <
    at('(prefers-reduced-motion: reduce)') &&
  at('(prefers-reduced-motion: reduce)') <
    at('(forced-colors: active)'),
  'conditional layers must stay in cascade order');
assert(bare.indexOf('@media', at('(forced-colors: active)') + 1) === -1,
  'forced-colors must be the final layer');

// (4) the contrast layer is one promotion only:
//     the three muted metadata selectors rise to
//     full text colour; no surface, rail, border
//     or signal token is repainted under contrast.
const contrast = bare.slice(at('(prefers-contrast: more)'),
  at('(prefers-reduced-motion: reduce)'));
assert(contrast.replace(/\s+/g, ' ').trim() ===
  '@media (prefers-contrast: more) { ' +
  '.card h3, .tc-app-header__sub, .tc-msg__id { ' +
  'color: var(--tc-text); } }',
  'contrast layer must promote only the muted trio: ' + contrast);

// (5) shipped PAGE mirrors the conditional tail
//     once, contiguously: contrast, then reduced
//     motion, then forced-colors, in that order,
//     so the live cascade matches the staged one.
const tail = '@media(prefers-contrast:more){.card h3,' +
  '.tc-app-header__sub,.tc-msg__id{color:var(--tc-text)}}' +
  '@media(prefers-reduced-motion:reduce){.room,.m{transition:none}}' +
  '@media(forced-colors:active){header,.card,.m,.item,' +
  '.tc-order-card{border-color:CanvasText;box-shadow:none}';
assert(page.split(tail).length === 2,
  'PAGE must mirror the conditional tail once, in order');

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

console.log('page-proof-main-design36-ok');
