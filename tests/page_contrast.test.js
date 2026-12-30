'use strict';
/* PAGE contrast wiring guard (design-16, opinion 1368):
   src/design/contrast.css wired into PAGE. Forced-colors
   was mapped, but prefers-contrast: more alone changed
   nothing: muted text/borders stayed low-contrast and
   raw base surfaces stayed muted. Screen-only,
   forced-colors:none scoped, token-only mixes, focus
   ring thickens on bare focusables. No markup,
   behaviour or polling change; no animation. Static
   guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/contrast.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

for (const sel of ['@media screen and (prefers-contrast: more)',
                   'and (forced-colors: none) {',
                   '--tc-text-muted:',
                   'color-mix(in srgb, var(--tc-text) 88%, var(--tc-bg))',
                   '--tc-border:',
                   'color-mix(in srgb, var(--tc-text) 55%, var(--tc-bg))',
                   'header .sub, .card h3, .room small, .item small,',
                   'color: var(--tc-text);',
                   'outline-width: 3px;']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged contrast.css must carry no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'contrast module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'contrast module must carry no emoji');
assert(!staged.includes('@media print'),
  'contrast module must stay screen-only');

const rule = '@media screen and (prefers-contrast:more) and ' +
  '(forced-colors:none){:root{--tc-text-muted:color-mix(in srgb,' +
  'var(--tc-text) 88%,var(--tc-bg));--tc-border:color-mix(in srgb,' +
  'var(--tc-text) 55%,var(--tc-bg))}header .sub,.card h3,.room small,' +
  '.item small,.empty{color:var(--tc-text)}' +
  ':focus-visible{outline-width:3px}}';
assert(page.includes(rule), 'PAGE CSS missing contrast rule');
assert(page.split(rule).length === 2, 'PAGE CSS duplicated contrast rule');
assert(page.indexOf(rule) >
       page.indexOf('@media screen and (max-width:900px){#log{height:46dvh}}'),
  'contrast rule must follow the viewport layer');
assert(page.indexOf(rule) < page.indexOf('</style>'),
  'contrast rule must stay inside the style block');
const block = page.slice(page.indexOf(rule));
assert(!/#[0-9a-fA-F]{3,8}\b/.test(block.slice(0, block.indexOf('</style>'))),
  'design-16 PAGE block must not add raw hex');
assert(page.includes('@media(forced-colors:active){:root{accent-color:Highlight}}'),
  'forced-colors layer lost');
assert(page.includes('@media print{:root{color-scheme:light}'),
  'print layer lost');
assert(page.includes('--tc-text-muted:#9aa3c7'),
  'default muted token lost');

assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');
assert(page.includes('<div id=log>'), 'pinned #log markup lost');

console.log('page-contrast-ok');
