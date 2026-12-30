'use strict';
/* PAGE badge forced-colors wiring guard (design-21,
   opinion 1546, discussion 1556, leader brainGAS 1541):
   src/design/badge.css forced-colors layer wired into
   PAGE. Staged badge.css had no forced-colors block and
   the design-06 PAGE rule collapsed received/working/
   done to identical Canvas/CanvasText solid, losing the
   shape cue exactly where colour is stripped. Received
   stays solid, working dashes, done doubles at tripled
   token width; label text always present, never colour
   alone. System colours/tokens only, no markup,
   behaviour or polling change. Static guard; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/badge.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

for (const sel of [
    '@media (forced-colors: active) {',
    'background: Canvas;',
    'border-color: CanvasText;',
    'color: CanvasText;',
    '.tc-badge--working { border-style: dashed; }',
    'border-style: double;',
    'border-width: calc(var(--tc-badge-border-width) * 3);']) {
  assert(staged.includes(sel), 'staged badge.css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged badge.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged badge.css must carry no emoji');
assert(!staged.includes('forced-color-adjust'),
  'badge must not opt out of forced-colors');

const rule = '@media(forced-colors:active){' +
  '.tc-badge{background:Canvas;border-color:CanvasText;' +
  'color:CanvasText}' +
  '.tc-badge--working{border-style:dashed}' +
  '.tc-badge--done{border-style:double;' +
  'border-width:calc(var(--tc-badge-border-width)*3)}}';
assert(page.includes(rule), 'PAGE CSS missing badge forced-colors rule');
assert(page.split(rule).length === 2,
  'PAGE CSS duplicated badge forced-colors rule');
// later than the design-06 badge rule it refines and the
// design-20 composer-focus layer, inside the style block
assert(page.indexOf(rule) >
       page.indexOf('@media(forced-colors:active){.tc-badge{' +
                    'background:Canvas;border-color:CanvasText;' +
                    'color:CanvasText}}'),
  'badge forced-colors rule must follow the design-06 badge rule');
assert(page.indexOf(rule) >
       page.indexOf('.tc-composer:focus-within{outline-color:Highlight}'),
  'badge forced-colors rule must follow the composer-focus layer');
assert(page.indexOf(rule) < page.indexOf('</style>'),
  'badge forced-colors rule must stay inside the style block');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(rule),
  'design-21 PAGE rule must not add raw hex');

// the token the rule uses is defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
assert(root[1].includes('--tc-badge-border-width:'),
  'token used by badge forced-colors not in PAGE :root');

// status modifiers and label markup stay as wired by
// design-06: shape cue complements, never replaces, text
for (const sel of ['.tc-badge--received{color:var(--tc-status-received-fg)',
                   '.tc-badge--working{color:var(--tc-status-working-fg)',
                   '.tc-badge--done{color:var(--tc-status-done-fg)']) {
  assert(page.includes(sel), 'PAGE badge modifier lost: ' + sel);
}
assert(page.includes("'<span class=\"tc-badge'"),
  'badge markup with modifier missing');
assert(page.includes('tc-badge__label'),
  'badge label markup missing');

console.log('page-badge-forced-colors-ok');
