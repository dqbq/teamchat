'use strict';
/* PAGE app-header identity bar guard (design-01):
   src/design/app-header.css wired into the PAGE header in
   teamserver.c. Brand title/subtitle and the Name +
   owner-token identity inputs were the last header surface
   on an inline style (margin-left:auto) and the generic
   input rule, with no wrap contract on narrow screens and
   no focus ring of their own. Now token-only classes push
   identity to the inline end, wrap it under the brand at
   <=560px, and give each input a 44px tap target plus a
   focus-visible ring. Adaptations pinned: bare <header>
   and <label>Name <input id=agent stay byte-exact for the
   earlier guards, so classes ride on title/sub/identity/
   inputs only; ids, values, autocomplete, aria-label,
   placeholder and type=password are unchanged, and the
   inline style is gone. Static guard; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/app-header.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, PAGE wires every class, no raw hex
// in the staged module (tokens.css owns colour values)
for (const cls of ['tc-app-header__title', 'tc-app-header__sub',
                   'tc-app-header__identity',
                   'tc-app-header__input']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
  assert(page.includes('.' + cls), 'PAGE CSS missing .' + cls);
  assert(page.includes(cls), 'PAGE markup missing ' + cls);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged app-header.css must stay token-only, no raw hex');

// PAGE style wires the staged selectors, token-only
for (const sel of [
  '.tc-app-header__title{margin:0;color:var(--tc-text);' +
    'font-family:var(--tc-font-sans);' +
    'font-size:var(--tc-font-size-lg);font-weight:700;' +
    'line-height:1.2;letter-spacing:.01em}',
  '.tc-app-header__sub{min-width:0;color:var(--tc-text-muted);' +
    'font-family:var(--tc-font-sans);' +
    'font-size:var(--tc-font-size-sm);line-height:1.4;' +
    'overflow-wrap:anywhere}',
  '.tc-app-header__identity{display:flex;flex-wrap:wrap;' +
    'align-items:center;gap:var(--tc-space-2);' +
    'margin-inline-start:auto;min-width:0;' +
    'color:var(--tc-text-muted);font-family:var(--tc-font-sans);' +
    'font-size:var(--tc-font-size-sm);line-height:1.4}',
  '.tc-app-header__input{min-height:var(--tc-tap-min);' +
    'min-width:0;padding:var(--tc-space-2) var(--tc-space-3);' +
    'background:var(--tc-bg);border:1px solid var(--tc-border);' +
    'border-radius:var(--tc-radius-sm);color:var(--tc-text);' +
    'font-family:var(--tc-font-sans);' +
    'font-size:var(--tc-font-size-md);line-height:1.4;' +
    'transition:border-color var(--tc-motion-badge)}',
  '.tc-app-header__input::placeholder{' +
    'color:var(--tc-text-muted);opacity:1}',
  '.tc-app-header__input:focus-visible{' +
    'outline:2px solid var(--tc-focus-ring);' +
    'outline-offset:2px;border-color:var(--tc-accent)}',
  '@media(max-width:560px){.tc-app-header__identity{' +
    'flex:1 1 100%;margin-inline-start:0}' +
    '.tc-app-header__input{flex:1 1 auto}}',
  '@media(prefers-reduced-motion:reduce)' +
    '{.tc-app-header__input{transition:none}}',
  '@media(forced-colors:active){.tc-app-header__title,' +
    '.tc-app-header__sub,.tc-app-header__identity' +
    '{color:CanvasText}.tc-app-header__input{background:Canvas;' +
    'border-color:ButtonText;color:CanvasText}' +
    '.tc-app-header__input:focus-visible' +
    '{outline-color:Highlight}}',
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// every token the wired rules use is a real tokens.css token
// (or the PAGE-aliased semantic --tc-bg/--tc-accent family)
// and defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-text', '--tc-text-muted', '--tc-bg',
                   '--tc-border', '--tc-accent', '--tc-focus-ring',
                   '--tc-font-sans', '--tc-font-size-sm',
                   '--tc-font-size-md', '--tc-font-size-lg',
                   '--tc-space-2', '--tc-space-3',
                   '--tc-radius-sm', '--tc-tap-min',
                   '--tc-motion-badge']) {
  assert(tokens.includes(tok + ':'),
    'token not in tokens.css: ' + tok);
  assert(root[1].includes(tok + ':'),
    'token used but not defined in PAGE: ' + tok);
}

// markup: classes wired, inline style gone, pinned strings
// and identity semantics byte-preserved
assert(page.includes(
  'Skip to message input</a>' +
  "<header title='App header: teamchat - " +
  "agent team contribution system'>" +
  '<h2 class=tc-app-header__title ' +
  "title='teamchat: agent team contribution system'>" +
  'teamchat</h2>' +
  "<span class='sub tc-app-header__sub' " +
  "title='agent team contribution system - teamchat subtitle'>" +
  'agent team contribution system</span>'),
  'app-header brand markup missing');
assert(page.includes(
  '<span class=tc-app-header__identity ' +
  "title='Identity: posting as you, no owner token set'>" +
  '<label>Name <input id=agent class=tc-app-header__input ' +
  'value=you size=10 autocomplete=username></label>'),
  'app-header name input markup missing');
assert(page.includes(
  '<input id=ownertoken type=password ' +
  'class=tc-app-header__input size=14 autocomplete=off ' +
  "aria-label='Owner token (if set)' " +
  "placeholder='owner token (if set)'></span></header>"),
  'app-header owner-token markup missing');
assert(!page.includes("style='margin-left:auto'"),
  'identity inline style must be gone');
// identity inputs still feed the composer payload unchanged
assert(page.includes('agent:agent.value'),
  'agent value must still feed payload');
assert(page.includes('owner_token:ownertoken.value'),
  'owner token must still feed payload');

console.log('page-app-header-ok');
