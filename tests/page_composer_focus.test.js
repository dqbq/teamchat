'use strict';
/* PAGE composer focus-within wiring guard (design-20,
   opinion 1511, leader brainGAS 1504):
   src/design/composer-focus.css wired into PAGE. The
   input/send :focus-visible rings stay; the composer
   row now also rings as one entry surface whenever a
   control inside it holds focus (mouse focus included,
   where :focus-visible may not fire). Screen-only,
   forced-colors Highlight, token-only, no markup,
   behaviour or polling change; no animation. Static
   guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync(
  'src/design/composer-focus.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

for (const sel of [
    '@media screen {',
    '.tc-composer:focus-within {',
    'outline: 2px solid var(--tc-focus-ring);',
    'outline-offset: var(--tc-space-1);',
    'border-radius: var(--tc-radius-md);',
    '@media (forced-colors: active) {',
    'outline-color: Highlight;']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged composer-focus.css must carry no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'composer-focus module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'composer-focus module must carry no emoji');
assert(!staged.includes('@media print'),
  'composer-focus module must stay screen-only');

const rule = '@media screen{.tc-composer:focus-within{' +
  'outline:2px solid var(--tc-focus-ring);' +
  'outline-offset:var(--tc-space-1);' +
  'border-radius:var(--tc-radius-md)}}' +
  '@media(forced-colors:active){.tc-composer:focus-within{' +
  'outline-color:Highlight}}';
assert(page.includes(rule), 'PAGE CSS missing composer-focus rule');
assert(page.split(rule).length === 2,
  'PAGE CSS duplicated composer-focus rule');
assert(page.indexOf(rule) >
       page.indexOf('prefers-reduced-transparency:reduce'),
  'composer-focus rule must follow the reduced-transparency layer');
assert(page.indexOf(rule) < page.indexOf('</style>'),
  'composer-focus rule must stay inside the style block');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(rule),
  'design-20 PAGE rule must not add raw hex');

// every token the new rule uses is defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-focus-ring', '--tc-space-1',
                   '--tc-radius-md']) {
  assert(root[1].includes(tok + ':'),
    'token used by composer-focus not in PAGE :root: ' + tok);
}

// the ring complements, never replaces, the per-control
// :focus-visible rings; staged shell stays unwired
assert(page.includes('.tc-composer-input:focus-visible{' +
  'outline:2px solid var(--tc-focus-ring);outline-offset:1px;' +
  'border-color:var(--tc-accent)}'),
  'composer input focus-visible ring lost');
assert(page.includes('.tc-composer-send:focus-visible{' +
  'outline:2px solid var(--tc-focus-ring);outline-offset:2px}'),
  'composer send focus-visible ring lost');
assert(!page.includes('.tc-composer{position:sticky'),
  'staged composer shell wired over the PAGE card shell');

assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');
assert(page.includes("<div class='row tc-composer'>"),
  'pinned composer row markup lost');
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');

console.log('page-composer-focus-ok');
