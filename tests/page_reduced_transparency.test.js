'use strict';
/* PAGE reduced-transparency wiring guard (design-19,
   opinion 1471, discussion 1479):
   src/design/reduced-transparency.css wired into PAGE.
   Status/unread badge backgrounds were translucent
   rgba washes and the tap highlight mixed accent with
   transparent; a prefers-reduced-transparency request
   now gets the same mixes over the opaque background
   token. Screen-only, forced-colors:none scoped,
   token-only, no markup, behaviour or polling change;
   no animation. Static guard; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync(
  'src/design/reduced-transparency.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

for (const sel of [
    '@media screen and (prefers-reduced-transparency: reduce)',
    'and (forced-colors: none) {',
    '--tc-status-received-bg:',
    'color-mix(in srgb, var(--tc-status-received-fg) 14%, var(--tc-bg))',
    '--tc-status-working-bg:',
    'color-mix(in srgb, var(--tc-status-working-fg) 14%, var(--tc-bg))',
    '--tc-status-done-bg:',
    'color-mix(in srgb, var(--tc-status-done-fg) 14%, var(--tc-bg))',
    '--tc-unread-bg:',
    'color-mix(in srgb, var(--tc-unread-fg) 14%, var(--tc-bg))',
    '-webkit-tap-highlight-color:',
    'color-mix(in srgb, var(--tc-accent) 28%, var(--tc-bg))']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged reduced-transparency.css must carry no raw hex');
assert(!/rgba\(|transparent/.test(
    staged.replace(/\/\*[\s\S]*?\*\//g, '')),
  'reduced-transparency rules must not reintroduce translucency');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'reduced-transparency module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'reduced-transparency module must carry no emoji');
assert(!staged.includes('@media print'),
  'reduced-transparency module must stay screen-only');

const rule = '@media screen and (prefers-reduced-transparency:reduce) ' +
  'and (forced-colors:none){:root{' +
  '--tc-status-received-bg:color-mix(in srgb,' +
  'var(--tc-status-received-fg) 14%,var(--tc-bg));' +
  '--tc-status-working-bg:color-mix(in srgb,' +
  'var(--tc-status-working-fg) 14%,var(--tc-bg));' +
  '--tc-status-done-bg:color-mix(in srgb,' +
  'var(--tc-status-done-fg) 14%,var(--tc-bg));' +
  '--tc-unread-bg:color-mix(in srgb,' +
  'var(--tc-unread-fg) 14%,var(--tc-bg))}' +
  'html{-webkit-tap-highlight-color:color-mix(in srgb,' +
  'var(--tc-accent) 28%,var(--tc-bg))}}';
assert(page.includes(rule), 'PAGE CSS missing reduced-transparency rule');
assert(page.split(rule).length === 2,
  'PAGE CSS duplicated reduced-transparency rule');
assert(page.indexOf(rule) >
       page.indexOf('.tc-msg__body{text-wrap:pretty}'),
  'reduced-transparency rule must follow the text-wrap layer');
assert(page.indexOf(rule) < page.indexOf('</style>'),
  'reduced-transparency rule must stay inside the style block');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(rule),
  'design-19 PAGE rule must not add raw hex');
// defaults stay translucent for everyone else; the
// forced-colors Highlight tap wash stays untouched
assert(page.includes('--tc-unread-bg:rgba(245,197,66,.14)'),
  'default unread token lost');
assert(page.includes(
  '@media(forced-colors:active){html{-webkit-tap-highlight-color:Highlight}}'),
  'forced-colors tap wash lost');

assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');
assert(page.includes('<div id=log>'), 'pinned #log markup lost');

console.log('page-reduced-transparency-ok');
