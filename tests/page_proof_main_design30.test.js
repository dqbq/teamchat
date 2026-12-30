'use strict';
/* PAGE proof-piece reflow/direction guard
   (design-30, leader #1966, owner #1566 verdict
   gate): PROOF ONLY -- premium design verdict
   pending, so no live look change: no PAGE edit,
   no staged proof-main.css edit. Distinct from
   design-23 (contrast), design-24 (focus),
   design-25 (token closure), design-26 (scale),
   design-27 (layout/motion/elevation), design-28
   (hierarchy/affordance) and design-29 (cascade/
   scope): this guard pins that the proof piece
   the owner is judging survives reflow -- narrow
   windows, browser zoom, larger text and RTL
   direction -- instead of only looking right at
   one desktop width in LTR. Rails are logical
   (border-inline-start) so owner/order meaning
   flips with direction; no physical left/right,
   float or text-align pins the piece to LTR; the
   centre column is minmax(0, 1fr) at both
   breakpoints so long words cannot blow the grid
   out; measure is capped (1440px shell, 72ch
   engineer, full-width owner, 100% narrow); no
   fixed height, nowrap or overflow clipping can
   cut zoomed text, and body leading stays
   unitless at or above 1.5 so it scales with
   font size. Known limit, pinned not hidden:
   the active-room inset shadow is a physical
   x-offset, so in RTL it stays on the left while
   the rails flip -- fixing that is a live visual
   change and waits for the owner verdict.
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

// (1) direction: logical rails, nothing physical.
//     Owner, order and order-card rails all use
//     border-inline-start, and forced-colors
//     recolours them through the logical longhand.
assert(!/\b(left|right)\b/.test(bare),
  'proof must not name physical left/right');
assert(!/\bfloat\s*:|text-align\s*:/.test(bare),
  'proof must not float or pin text alignment');
assert((bare.match(/border-inline-start\s*:/g) || []).length === 3,
  'owner/order/order-card rails must stay logical');
assert((bare.match(/border-inline-start-color\s*:/g) || []).length === 2,
  'forced-colors rails must stay logical');
for (const mirror of [
  'border-inline-start:var(--tc-space-1) solid var(--tc-owner-accent)',
  'border-inline-start:var(--tc-space-1) solid var(--tc-order-accent)']) {
  assert(page.split(mirror).length === 2,
    'PAGE must mirror logical rail once: ' + mirror);
}
// pinned limit: active-room rail is a physical
// inset shadow offset; count it so a silent
// second physical offset cannot creep in, and
// the RTL fix stays a verdict-gated change.
assert((bare.match(/box-shadow:\s*inset\s+var\(--tc-space-1\)\s+0\s+0/g)
  || []).length === 1,
  'active-room inset rail must stay the one physical offset');

// (2) reflow: the centre column can always
//     shrink, the shell and measure are capped,
//     and the narrow step-down is one column.
assert((bare.match(/minmax\(0,\s*1fr\)/g) || []).length === 2,
  'centre column must be minmax(0, 1fr) at both breakpoints');
assert(bare.includes('max-width: 1440px'),
  'proof shell must keep its 1440px cap');
assert(bare.includes('max-width: min(72ch, 94%)'),
  'engineer measure must stay capped at 72ch/94%');
assert(bare.includes('max-width: 100%'),
  'owner/narrow messages must stay full width, never wider');
for (const mirror of [
  'grid-template-columns:var(--tc-sidebar-w) minmax(0,1fr) 300px',
  'grid-template-columns:minmax(0,1fr)',
  'max-width:1440px', 'max-width:min(72ch,94%)']) {
  assert(page.includes(mirror),
    'PAGE must mirror reflow rule: ' + mirror);
}

// (3) zoom/text resilience: nothing in the proof
//     can clip enlarged text -- no fixed height
//     (min-height tap target excepted), no nowrap,
//     no overflow clipping, no ellipsis -- and
//     leading is unitless so it scales with type.
assert(!/(^|[;{]\s*)height\s*:/m.test(bare),
  'proof must not fix a height zoomed text can outgrow');
assert(!/white-space\s*:\s*nowrap/.test(bare),
  'proof must not nowrap message text');
assert(!/overflow\s*:|text-overflow\s*:/.test(bare),
  'proof must not clip or ellipsise content');
const leadings = [...bare.matchAll(/line-height\s*:\s*([\d.]+)\s*;/g)]
  .map(m => parseFloat(m[1]));
assert(leadings.length >= 4,
  'proof leading rules collapsed: ' + leadings.length);
assert(Math.max(...leadings) >= 1.6,
  'owner body leading must stay the loosest');
assert(leadings.filter(v => v >= 1.5).length >= 3,
  'body/message/item leading must stay at or above 1.5');
assert(page.includes('line-height:1.6'),
  'PAGE must mirror owner leading');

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

console.log('page-proof-main-design30-ok');
