'use strict';
/* PAGE selection wiring guard (ui-03):
   src/design/selection.css wired into PAGE. Copying a
   verdict or commit hash out of the log is core work, but
   selection and the input caret were default OS colours
   on the dark token palette. Now selected text is
   page-background on accent, inputs carry an accent
   caret, forced-colors uses Highlight/HighlightText.
   No markup, behaviour or polling change; module carries
   no animation. Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/selection.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, token-only, no animation, no emoji
for (const sel of ['::selection {',
                   'background: var(--tc-accent);',
                   'color: var(--tc-bg);',
                   'caret-color: var(--tc-accent);',
                   '@media (forced-colors: active)',
                   'background: Highlight;',
                   'color: HighlightText;']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged selection.css must stay token-only, no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'selection module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'selection module must carry no emoji');

// PAGE wires the exact rules, once each
for (const sel of [
  '::selection{background:var(--tc-accent);color:var(--tc-bg)}',
  'input{caret-color:var(--tc-accent)}',
  '@media(forced-colors:active){::selection{background:Highlight;color:HighlightText}input{caret-color:Highlight}}'
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
  assert(page.split(sel).length === 2, 'PAGE CSS duplicated ' + sel);
}
// wired after the scrollbar layer, still inside <style>
assert(page.indexOf('::selection{') >
       page.indexOf('#log,.tc-room-list{scrollbar-width:thin'),
  'selection rules must follow the scrollbar layer');
assert(page.indexOf('::selection{') < page.indexOf('</style>'),
  'selection rules must stay inside the style block');

// every token the wired rules use is a real tokens.css token
// and is defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-accent', '--tc-bg']) {
  assert(tokens.includes(tok + ':'),
    'token not in tokens.css: ' + tok);
  assert(root[1].includes(tok + ':'),
    'token used but not defined in PAGE: ' + tok);
}

// markup untouched: composer and identity inputs keep ids
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');
assert(page.includes('<input id=agent class=tc-app-header__input'),
  'pinned identity input markup lost');
assert(page.includes('<div id=log>'), 'pinned #log markup lost');

console.log('page-selection-ok');
