'use strict';
/* PAGE touch wiring guard (design-14, opinion 1301):
   src/design/touch.css wired into PAGE. Mobile browsers
   still owned three defaults: the grey tap flash on the
   dark token palette, double-tap-zoom delay on controls,
   and iOS landscape text inflation reflowing the log.
   Now tap feedback is a translucent accent-token wash
   (kept, not removed), controls use manipulation touch
   handling with pinch zoom untouched, and text size
   stays as authored. Forced-colors uses Highlight.
   No markup, behaviour or polling change; module carries
   no animation. Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/touch.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, token-only, no animation, no emoji
for (const sel of ['html {',
                   '-webkit-text-size-adjust: 100%;',
                   'text-size-adjust: 100%;',
                   '-webkit-tap-highlight-color:',
                   'color-mix(in srgb, var(--tc-accent) 28%, transparent)',
                   'button, a, input {',
                   'touch-action: manipulation;',
                   '@media (forced-colors: active)',
                   '-webkit-tap-highlight-color: Highlight;']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged touch.css must stay token-only, no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'touch module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'touch module must carry no emoji');
// tap feedback is a wash, never switched off entirely
assert(!staged.includes('-webkit-tap-highlight-color: transparent'),
  'tap feedback must not be removed');
// pinch zoom stays available: no user-scalable lock anywhere
assert(!page.includes('user-scalable'),
  'viewport must not lock pinch zoom');

// PAGE wires the exact rules, once each
for (const sel of [
  'html{-webkit-text-size-adjust:100%;text-size-adjust:100%;' +
    '-webkit-tap-highlight-color:color-mix(in srgb,' +
    'var(--tc-accent) 28%,transparent)}',
  'button,a,input{touch-action:manipulation}',
  '@media(forced-colors:active){html{' +
    '-webkit-tap-highlight-color:Highlight}}'
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
  assert(page.split(sel).length === 2, 'PAGE CSS duplicated ' + sel);
}
// wired after the safe-area layer, still inside <style>
assert(page.indexOf('html{-webkit-text-size-adjust') >
       page.indexOf('@media screen{header{'),
  'touch rules must follow the safe-area layer');
assert(page.indexOf('html{-webkit-text-size-adjust') <
       page.indexOf('</style>'),
  'touch rules must stay inside the style block');
// the wired block itself carries no raw hex
const block = page.slice(page.indexOf('html{-webkit-text-size-adjust'));
assert(!/#[0-9a-fA-F]{3,8}\b/.test(block.slice(0, block.indexOf('</style>'))),
  'design-14 PAGE block must not add raw hex');

// every token the wired rules use is a real tokens.css token
// and is defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
assert(tokens.includes('--tc-accent:'),
  'token not in tokens.css: --tc-accent');
assert(root[1].includes('--tc-accent:'),
  'token used but not defined in PAGE: --tc-accent');

// markup untouched: skip link, composer and identity inputs
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');
assert(page.includes('<input id=agent class=tc-app-header__input'),
  'pinned identity input markup lost');
assert(page.includes('<div id=log>'), 'pinned #log markup lost');

console.log('page-touch-ok');
