'use strict';
/* PAGE autofill wiring guard (design-05):
   src/design/autofill.css wired into PAGE. The header
   Name field invites autofill (autocomplete=username)
   but no autofill rule existed, so the browser painted
   autofilled values pale over the dark header input;
   the dark color-scheme declaration does not stop
   autofill paint. Now autofilled text reads in the
   text token on the page-background token, caret stays
   accent, forced-colors hands text to CanvasText and
   drops the covering shadow. Standard and vendor
   pseudo-classes stay separate rules: one unknown
   selector in a list drops the whole rule. No markup,
   autocomplete, behaviour or polling change; module
   carries no animation. Static guard; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/autofill.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, token-only, no animation, no emoji
for (const sel of ['.tc-app-header__input:-webkit-autofill {',
                   '-webkit-text-fill-color: var(--tc-text);',
                   'caret-color: var(--tc-accent);',
                   'box-shadow: inset 0 0 0 1000px var(--tc-bg);',
                   '.tc-app-header__input:autofill {',
                   'background: var(--tc-bg);',
                   'color: var(--tc-text);',
                   '@media (forced-colors: active)',
                   '-webkit-text-fill-color: CanvasText;',
                   'box-shadow: none;']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged autofill.css must stay token-only, no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'autofill module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'autofill module must carry no emoji');
// scoped to the header inputs, never a bare global rule
assert(!/^input:/m.test(staged) && !/^:autofill/m.test(staged),
  'autofill rules must stay scoped to the header inputs');

// PAGE wires the exact rules, once each
for (const sel of [
  '.tc-app-header__input:-webkit-autofill{-webkit-text-fill-color:var(--tc-text);caret-color:var(--tc-accent);box-shadow:inset 0 0 0 1000px var(--tc-bg)}',
  '.tc-app-header__input:autofill{background:var(--tc-bg);color:var(--tc-text)}',
  '@media(forced-colors:active){.tc-app-header__input:-webkit-autofill{-webkit-text-fill-color:CanvasText;box-shadow:none}}'
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
  assert(page.split(sel).length === 2, 'PAGE CSS duplicated ' + sel);
}
// wired after the scroll-chain layer, inside <style>
assert(page.indexOf('.tc-app-header__input:-webkit-autofill{') >
       page.indexOf('#log{overscroll-behavior:contain}'),
  'autofill rules must follow the scroll-chain layer');
assert(page.indexOf('.tc-app-header__input:-webkit-autofill{') <
       page.indexOf('</style>'),
  'autofill rules must stay inside the style block');
// the covering shadow only matches because the header
// input surface really is the page-background token
assert(page.includes('.tc-app-header__input{min-height:var(--tc-tap-min);min-width:0;padding:var(--tc-space-2) var(--tc-space-3);background:var(--tc-bg);'),
  'header input background is no longer the page-bg token');

// every token the wired rules use is real and in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-text', '--tc-accent', '--tc-bg']) {
  assert(tokens.includes(tok + ':'),
    'token not in tokens.css: ' + tok);
  assert(root[1].includes(tok + ':'),
    'token used but not defined in PAGE: ' + tok);
}

// autofill behaviour itself untouched: attributes pinned
assert(page.includes('autocomplete=username'),
  'Name field autocomplete attribute lost');
assert(page.includes('autocomplete=off'),
  'owner-token autocomplete attribute lost');
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');

console.log('page-autofill-ok');
