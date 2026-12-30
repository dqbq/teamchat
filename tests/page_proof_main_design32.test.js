'use strict';
/* PAGE proof-piece colour-role guard (design-32,
   leader #2043, opinion #2048, owner #1566 verdict
   gate): PROOF ONLY -- premium design verdict
   pending, so no live look change: no PAGE edit,
   no staged proof-main.css edit. Distinct from
   design-23 (contrast), design-24 (focus),
   design-25 (token closure), design-26 (scale),
   design-27 (layout/motion/elevation), design-28
   (hierarchy/affordance), design-29 (cascade/
   scope), design-30 (reflow/direction) and
   design-31 (paint-only state/stacking): this
   guard pins that every colour token in the proof
   the owner is judging keeps one semantic role.
   Surfaces paint backgrounds only, text tokens
   paint text only, the border token paints
   hairlines only, and the signal tokens (accent,
   owner, order, focus) paint rails, hover borders
   and the focus outline only -- never body text
   or a filled background, so a signal can never
   be diluted into decoration or drown the text it
   marks. System colours (CanvasText/Highlight)
   stay inside forced-colors, transparent stays
   the one reserved room border, and no raw colour
   function can bypass the token registry. Token-
   only, no raw hex/emoji, composer untouched (ui
   lane). Static guard; CI judge, no local test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');

// Every innermost declaration block, so media-query
// preludes (max-width) are never read as declarations.
const decls = [];
for (const block of bare.matchAll(/\{([^{}]*)\}/g)) {
  for (const part of block[1].split(';')) {
    const at = part.indexOf(':');
    if (at > 0) decls.push([part.slice(0, at).trim(),
      part.slice(at + 1).trim()]);
  }
}
assert(decls.length >= 80,
  'proof declarations collapsed: ' + decls.length);

// (1) one role per colour token: the properties a
//     token may appear in, and no others. Signal
//     tokens get rails/outlines, never color or
//     background; text tokens never fill a surface.
const ROLES = {
  '--tc-bg': ['background'],
  '--tc-surface': ['background'],
  '--tc-surface-raised': ['background'],
  '--tc-text': ['color'],
  '--tc-text-muted': ['color'],
  '--tc-border': ['border', 'border-bottom', 'border-color'],
  '--tc-accent': ['border-color', 'box-shadow'],
  '--tc-owner-accent': ['border-inline-start'],
  '--tc-order-accent': ['border-inline-start'],
  '--tc-focus-ring': ['outline'],
  '--tc-shadow-card': ['box-shadow'],
};
for (const [token, props] of Object.entries(ROLES)) {
  const uses = decls.filter(([, value]) =>
    value.includes('var(' + token + ')'));
  assert(uses.length >= 1, 'colour token unused: ' + token);
  for (const [prop] of uses) {
    assert(props.includes(prop),
      token + ' out of role in ' + prop);
  }
}
// No colour-bearing property may dodge the registry
// with a keyword fallback that inherits a stranger's
// colour, and transparent is only the reserved
// room border design-31 pins.
for (const [prop, value] of decls) {
  if (/^(color|background|border|outline|box-shadow)/.test(prop)) {
    assert(!/\b(inherit|initial|unset|revert)\b/.test(value),
      prop + ' must name its colour token: ' + value);
  }
  if (value.includes('transparent')) {
    assert(prop === 'border',
      'transparent only reserves the room border: ' + prop);
  }
}
assert((bare.match(/\btransparent\b/g) || []).length === 1,
  'proof must carry exactly one transparent');

// (2) system colours belong to forced-colors alone:
//     outside it they would override the palette the
//     owner is judging; inside it they may only
//     recolour hairlines, rails and outlines.
const forcedAt = bare.indexOf('@media (forced-colors: active)');
assert(forcedAt > 0, 'forced-colors layer missing');
for (const name of ['CanvasText', 'Highlight']) {
  assert(!bare.slice(0, forcedAt).includes(name),
    name + ' must stay inside forced-colors');
}
assert((bare.match(/\bCanvasText\b/g) || []).length === 2,
  'CanvasText count drifted');
assert((bare.match(/\bHighlight\b/g) || []).length === 3,
  'Highlight count drifted');
assert(!/\b(rgb|rgba|hsl|hsla|oklch|color-mix)\s*\(/.test(bare),
  'proof must not bypass tokens with a colour function');

// (3) shipped PAGE mirrors the roles once: body
//     surface+text, owner/order rails on their own
//     signal tokens, focus outline on its token.
for (const mirror of [
  'body{background:var(--tc-bg);color:var(--tc-text);',
  '.tc-msg--owner{align-self:stretch;max-width:100%;' +
    'background:var(--tc-surface);border-inline-start:' +
    'var(--tc-space-1) solid var(--tc-owner-accent);',
  '.tc-msg--order{border-inline-start:var(--tc-space-1) ' +
    'solid var(--tc-order-accent)}',
  '.m:focus-within{outline:2px solid var(--tc-focus-ring);' +
    'outline-offset:2px}',
  '.room.on{background:var(--tc-surface-raised);' +
    'border-color:var(--tc-border);']) {
  assert(page.split(mirror).length === 2,
    'PAGE must mirror colour role once: ' + mirror);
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

console.log('page-proof-main-design32-ok');
