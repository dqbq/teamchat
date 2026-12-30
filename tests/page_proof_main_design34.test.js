'use strict';
/* PAGE proof-piece typography guard (design-34,
   leader #2123, opinion #2137, blocked #2140,
   owner #1566 verdict gate): PROOF ONLY -- premium
   design verdict pending, so no live look change:
   no PAGE edit, no staged proof-main.css edit.
   Distinct from design-23 (contrast), design-24
   (focus), design-25 (token closure), design-26
   (scale), design-27 (layout/motion/elevation),
   design-28 (hierarchy/affordance), design-29
   (cascade/scope), design-30 (reflow/direction),
   design-31 (paint-only state/stacking),
   design-32 (colour role) and design-33 (flat
   surface): this guard pins how type itself is
   set in the proof the owner is judging. One
   family, declared once on body from the sans
   token and inherited everywhere -- no component
   may fork the voice with its own stack, style
   or feature settings. Sizes spend font-size
   tokens only (the +1px calc steps are the only
   arithmetic), weights stay a numeric ladder
   with no keyword aliases, leading is unitless
   so it scales with size, tracking stays inside
   the tight-display to wide-eyebrow band, case
   transform belongs to the eyebrow alone (the
   room title explicitly opts out), and tabular
   numerals belong to the message id alone so
   ids align without forcing figures on prose.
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
const values = prop => decls.filter(([p]) => p === prop)
  .map(([, value]) => value);
const count = (list, want) =>
  list.filter(value => value === want).length;

// (1) one voice: the family is set once, on body,
//     from the token; nothing forks style, stretch,
//     kerning or OpenType features per component.
assert(JSON.stringify(values('font-family')) ===
  JSON.stringify(['var(--tc-font-sans)']),
  'proof must set one token family, on body only');
for (const banned of ['font', 'font-style', 'font-stretch',
    'font-kerning', 'font-feature-settings',
    'font-variation-settings', 'text-decoration',
    'text-indent', 'word-spacing']) {
  assert(!decls.some(([prop]) => prop === banned),
    'proof type must not fork via ' + banned);
}

// (2) sizes spend tokens only: sm meta x4, the
//     md+1 reading step x3 (room, message, narrow
//     owner), lg+1 room title, lg owner body and
//     xl brand -- no raw px size can sneak a new
//     hierarchy level past the scale.
const sizes = values('font-size');
assert(sizes.length === 10,
  'proof font-size count drifted: ' + sizes.length);
for (const value of sizes) {
  assert(/^(var\(--tc-font-size-(sm|lg|xl)\)|calc\(var\(--tc-font-size-(md|lg)\) \+ 1px\))$/
    .test(value), 'font-size must spend a token: ' + value);
}
assert(count(sizes, 'var(--tc-font-size-sm)') === 4,
  'small type is sub, eyebrow, agent and id only');
assert(count(sizes, 'calc(var(--tc-font-size-md) + 1px)') === 3,
  'reading step is room, message, narrow owner only');

// (3) weight is a numeric ladder, never keywords:
//     650 active room, 700 eyebrow and agent,
//     750 room title, 800 brand.
const weights = values('font-weight');
assert(weights.length === 5,
  'proof font-weight count drifted: ' + weights.length);
for (const value of weights) {
  assert(/^\d+$/.test(value) && Number(value) >= 650 &&
    Number(value) <= 800,
    'weight must stay on the numeric ladder: ' + value);
}
assert(count(weights, '700') === 2 &&
  count(weights, '650') === 1 && count(weights, '750') === 1 &&
  count(weights, '800') === 1,
  'weight ladder drifted: ' + weights.join(','));

// (4) leading unitless and bounded (1.15 display
//     to 1.6 owner), tracking inside -.02em..12em,
//     case for the eyebrow alone with the room
//     title opting out, tabular figures for the
//     message id alone.
const leadings = values('line-height');
assert(leadings.length === 5,
  'proof line-height count drifted: ' + leadings.length);
for (const value of leadings) {
  assert(/^\d+(\.\d+)?$/.test(value) &&
    Number(value) >= 1.15 && Number(value) <= 1.6,
    'leading must stay unitless in band: ' + value);
}
const tracking = values('letter-spacing');
assert(tracking.length === 5,
  'proof letter-spacing count drifted: ' + tracking.length);
for (const value of tracking) {
  assert(/^-?\.\d+em$/.test(value) &&
    Math.abs(parseFloat(value)) <= 0.12,
    'tracking must stay in band: ' + value);
}
assert(JSON.stringify(values('text-transform').sort()) ===
  JSON.stringify(['none', 'uppercase']),
  'case transform is eyebrow uppercase, title none');
assert(JSON.stringify(values('font-variant-numeric')) ===
  JSON.stringify(['tabular-nums']),
  'tabular numerals belong to the message id alone');

// (5) shipped PAGE mirrors the type setting once:
//     body voice, brand, eyebrow and id rules.
for (const mirror of [
  'body{background:var(--tc-bg);color:var(--tc-text);' +
    'font-family:var(--tc-font-sans);line-height:1.55;' +
    'letter-spacing:.005em}',
  '.tc-app-header__title{font-size:var(--tc-font-size-xl);' +
    'font-weight:800;letter-spacing:-.02em;line-height:1.15}',
  '.card h3{margin:0 0 var(--tc-space-3);' +
    'color:var(--tc-text-muted);' +
    'font-size:var(--tc-font-size-sm);font-weight:700;' +
    'letter-spacing:.12em;text-transform:uppercase}',
  '.tc-msg__id{color:var(--tc-text-muted);' +
    'font-size:var(--tc-font-size-sm);' +
    'font-variant-numeric:tabular-nums}']) {
  assert(page.split(mirror).length === 2,
    'PAGE must mirror type rule once: ' + mirror);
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

console.log('page-proof-main-design34-ok');
