'use strict';
/* PAGE native-controls wiring guard (design-04):
   src/design/native-controls.css wired into PAGE. PAGE
   ships dark-only (light tokens not wired, pinned by
   the tokens guard) but never declared its scheme, so
   native widgets author CSS does not paint rendered
   light on the dark token palette. Now the root
   declares color-scheme dark, accent-color rides the
   accent token, forced-colors hands it to Highlight.
   No markup, behaviour or polling change; module
   carries no animation. Static guard; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/native-controls.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, token-only, no animation, no emoji
for (const sel of [':root {',
                   'color-scheme: dark;',
                   'accent-color: var(--tc-accent);',
                   '@media (forced-colors: active)',
                   'accent-color: Highlight;']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged native-controls.css must stay token-only, no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'native-controls module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'native-controls module must carry no emoji');
// dark alone stays truthful only while PAGE wires no
// light scheme; if that lands, this guard must change
assert(!page.includes('prefers-color-scheme'),
  'light scheme wired: color-scheme must become light dark');
// declaration only: the module comment names the future
// light dark value, which a bare phrase check false-matches
assert(!/color-scheme:\s*light/.test(staged),
  'staged css must not claim a light scheme PAGE lacks');

// PAGE wires the exact rules, once each
for (const sel of [
  ':root{color-scheme:dark;accent-color:var(--tc-accent)}',
  '@media(forced-colors:active){:root{accent-color:Highlight}}'
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
  assert(page.split(sel).length === 2, 'PAGE CSS duplicated ' + sel);
}
// wired after the forced-colors base layer, inside <style>
assert(page.indexOf(':root{color-scheme:dark') >
       page.indexOf('a{color:LinkText}}'),
  'native-controls rules must follow the forced-colors base');
assert(page.indexOf(':root{color-scheme:dark') <
       page.indexOf('</style>'),
  'native-controls rules must stay inside the style block');

// accent token is real and defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
assert(tokens.includes('--tc-accent:'),
  'token not in tokens.css: --tc-accent');
assert(root[1].includes('--tc-accent:'),
  'token used but not defined in PAGE: --tc-accent');

// markup untouched: pinned composer and log keep ids
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');
assert(page.includes('<div id=log>'), 'pinned #log markup lost');
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');

console.log('page-native-controls-ok');
