'use strict';
/* PAGE proof-piece focus/hover affordance guard
   (design-35, leader #2165, opinion #2168,
   owner #1566 verdict gate): PROOF ONLY --
   premium design verdict pending, so no live
   look change: no PAGE edit, no staged
   proof-main.css edit. Distinct from design-24
   (the focus-within ring refinement itself)
   and design-28 (never colour alone): this
   guard pins the whole affordance system the
   owner is judging -- exactly two hover states,
   both paint-only so nothing moves under the
   pointer, keyboard focus carried by the PAGE
   global :focus-visible ring plus the card
   :focus-within outline, no outline ever
   suppressed, transitions covering exactly the
   hovered properties and killed under reduced
   motion, and forced-colors handing every
   outline to Highlight. The staged proof adds
   no :focus-visible of its own: focusables in
   the proof inherit the one global ring, so a
   second ring style cannot fork. Token-only,
   no raw hex/emoji, composer untouched (ui
   lane). Static guard; CI judge, no local
   build/test. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const bare = staged.replace(/\/\*[\s\S]*?\*\//g, '');
// selector -> declaration block, staged layer only
const rules = [...bare.matchAll(/([^{}]+)\{([^{}]*)\}/g)]
  .map(([, sel, body]) => [sel.trim(), body.trim()])
  .filter(([sel]) => !sel.startsWith('@media'));
assert(rules.length >= 25,
  'proof rules collapsed: ' + rules.length);
const declsOf = body => body.split(';').filter(Boolean)
  .map(part => part.slice(0, part.indexOf(':')).trim());

// (1) exactly two hover states, paint-only: the
//     room lifts its surface, the message border
//     signals -- neither may move layout, resize,
//     transform or fake a pointer cursor.
const hovers = rules.filter(([sel]) => sel.includes(':hover'));
assert(JSON.stringify(hovers.map(([sel]) => sel)) ===
  JSON.stringify(['.room:hover', '.m:hover']),
  'proof hover set drifted: ' + hovers.map(([s]) => s).join(','));
assert(JSON.stringify(hovers.map(([, body]) => body)) ===
  JSON.stringify(['background: var(--tc-surface-raised);',
    'border-color: var(--tc-accent);']),
  'hover states must stay token paint only');
for (const [sel, body] of hovers) {
  for (const prop of declsOf(body)) {
    assert(['background', 'border-color'].includes(prop),
      sel + ' hover must not touch layout via ' + prop);
  }
}
assert(!/cursor\s*:/.test(bare),
  'proof must not fake pointer affordance with cursor');

// (2) focus: the staged proof carries no
//     :focus-visible fork; its only focus rules
//     are the card :focus-within outline (screen)
//     and its forced-colors Highlight hand-off.
assert(!bare.includes(':focus-visible'),
  'staged proof must inherit the global focus-visible ring');
const focuses = rules.filter(([sel]) => sel.includes(':focus'));
assert(JSON.stringify(focuses.map(([sel]) => sel)) ===
  JSON.stringify(['.m:focus-within', '.m:focus-within']),
  'proof focus set drifted: ' + focuses.map(([s]) => s).join(','));
assert(focuses[0][1].includes(
  'outline: 2px solid var(--tc-focus-ring)') &&
  focuses[0][1].includes('outline-offset: 2px'),
  'card focus outline must stay 2px token ring, offset 2px');
assert(focuses[1][1] === 'outline-color: Highlight;',
  'forced-colors focus must hand outline to Highlight');
// no outline is ever suppressed in the proof
assert(!/outline\s*:\s*(none|0)\b/.test(bare) &&
  !/outline-(width|style)\s*:\s*(0|none)\b/.test(bare),
  'proof must never suppress an outline');
// every staged outline is 2px solid, token or Highlight
for (const [, value] of bare.matchAll(/outline:\s*([^;]+);/g)) {
  assert(/^2px solid (var\(--tc-focus-ring\)|Highlight)$/.test(value),
    'outline must stay 2px solid token/Highlight: ' + value);
}

// (3) transitions cover exactly the hovered
//     properties, on the badge motion token, and
//     reduced motion stills both hoverables.
const transitions = [...bare.matchAll(/transition:\s*([^;]+);/g)]
  .map(([, value]) => value.replace(/\s+/g, ' '));
assert(JSON.stringify(transitions) === JSON.stringify([
  'background-color var(--tc-motion-badge), ' +
    'border-color var(--tc-motion-badge)',
  'border-color var(--tc-motion-badge)', 'none']),
  'transition set drifted: ' + transitions.join(' | '));
assert(bare.includes(
  '@media (prefers-reduced-motion: reduce) {\n' +
  '  .room, .m { transition: none; }'),
  'reduced motion must still room and message hover');

// (4) shipped PAGE mirrors the system once: the
//     two token hovers, the card focus outline,
//     and exactly one global :focus-visible ring
//     (component rings are class-scoped, the bare
//     selector is the single inherited default),
//     with forced-colors Highlight hand-off.
for (const mirror of [
  '.room:hover{background:var(--tc-surface-raised)}',
  '.m:hover{border-color:var(--tc-accent)}',
  '.m:focus-within{outline:2px solid var(--tc-focus-ring);' +
    'outline-offset:2px}',
  '.m:focus-within{outline-color:Highlight}',
  '.room.on{outline:2px solid Highlight;outline-offset:-2px;' +
    'box-shadow:none}',
  '.room,.m{transition:none}']) {
  assert(page.split(mirror).length === 2,
    'PAGE must mirror affordance rule once: ' + mirror);
}
const globalRing = [...page.matchAll(
  /(^|[^.\w-]):focus-visible\{outline:2px solid var\(--tc-focus-ring\);outline-offset:2px\}/g)];
assert(globalRing.length === 1,
  'PAGE must keep exactly one global focus-visible ring: ' +
  globalRing.length);
assert(page.includes(':focus-visible{outline-color:Highlight}'),
  'global ring must hand to Highlight in forced-colors');
// hover never outranks focus in cascade order:
// the card focus rule follows the message hover
assert(page.indexOf('.m:focus-within{outline:2px') >
  page.indexOf('.m:hover{border-color:var(--tc-accent)}'),
  'focus outline must follow hover in the proof layer');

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

console.log('page-proof-main-design35-ok');
