'use strict';
/* PAGE proof-piece refinement guard (design-23, leader
   #1703, opinion #1716, owner #1566 verdict gate):
   design-22 proof piece only, design does not spread
   until the owner judges. Two pins: (1) spacing -- the
   message body carries a space-2 top margin under the
   agent/id meta line, staged in proof-main.css and
   mirrored once in PAGE, owner and engineer alike;
   (2) numeric contrast -- the shipped PAGE :root token
   values the proof piece paints with must keep WCAG
   ratios on the proof surfaces: text and muted text
   at least 4.5 (AA normal text, the meta line is
   12px), accent/owner/order/focus rails at least 3
   (non-text). Values are parsed from PAGE, never
   restated here, so a token edit that drops a ratio
   fails CI instead of quietly dimming the proof
   piece the owner is about to judge. Token-only, no
   raw hex or emoji in the staged layer, composer
   untouched (ui lane). Static guard; CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// spacing refinement: staged + PAGE mirror, exactly once
const stagedRule = '.m .tc-msg__body { margin-top: var(--tc-space-2); }';
assert(staged.includes(stagedRule), 'staged spacing rule missing');
assert(staged.split(stagedRule).length === 2,
  'staged spacing rule duplicated');
const pageRule = '.m .tc-msg__body{margin-top:var(--tc-space-2)}';
assert(page.includes(pageRule), 'PAGE spacing rule missing');
assert(page.split(pageRule).length === 2, 'PAGE spacing rule duplicated');
assert(page.indexOf(pageRule) > page.indexOf('.tc-msg__id{'),
  'spacing rule must follow the meta line rule');
assert(page.indexOf(pageRule) <
       page.indexOf('.tc-msg--owner{align-self:stretch'),
  'spacing rule must stay inside the proof layer order');
assert(page.indexOf(pageRule) < page.indexOf('</style>'),
  'spacing rule must stay inside the style block');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer interaction');

// numeric contrast from the shipped PAGE :root values
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
function token(name) {
  const m = root[1].match(new RegExp(name + ':(#[0-9a-fA-F]{6})'));
  assert(m, 'PAGE :root missing hex token ' + name);
  return m[1];
}
function luminance(hex) {
  const ch = [1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16) / 255)
    .map(c => c <= 0.03928 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4));
  return 0.2126 * ch[0] + 0.7152 * ch[1] + 0.0722 * ch[2];
}
function ratio(fg, bg) {
  const a = luminance(token(fg));
  const b = luminance(token(bg));
  return (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05);
}
const surfaces = ['--tc-bg', '--tc-surface', '--tc-surface-raised'];
for (const fg of ['--tc-text', '--tc-text-muted']) {
  for (const bg of surfaces) {
    assert(ratio(fg, bg) >= 4.5,
      fg + ' on ' + bg + ' below AA 4.5: ' + ratio(fg, bg).toFixed(2));
  }
}
for (const fg of ['--tc-accent', '--tc-owner-accent',
                  '--tc-order-accent', '--tc-focus-ring']) {
  for (const bg of surfaces) {
    assert(ratio(fg, bg) >= 3,
      fg + ' on ' + bg + ' below non-text 3: ' + ratio(fg, bg).toFixed(2));
  }
}

console.log('page-proof-main-design23-ok');
