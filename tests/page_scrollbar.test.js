'use strict';
/* PAGE scrollbar wiring guard (design-02):
   src/design/scrollbar.css wired into the PAGE scroll
   regions in teamserver.c. The message log and room list
   were the last surfaces on default OS scrollbars; now both
   get a thin token-coloured bar with a stable gutter, a
   hover-brightened thumb and a forced-colors thumb.
   Adaptations pinned: the staged .tc-scroll-region class is
   not added to markup (#log markup is pinned by earlier
   guards, the room list already carries .tc-room-list), so
   PAGE wires the same declarations on those existing
   selectors; no markup, behaviour or polling change, and
   the module carries no animation. Static guard; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/scrollbar.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, token-only, no animation to disable
for (const sel of ['.tc-scroll-region {',
                   'scrollbar-width: thin;',
                   'scrollbar-gutter: stable;',
                   '.tc-scroll-region::-webkit-scrollbar-thumb:hover',
                   '@media (forced-colors: active)']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged scrollbar.css must stay token-only, no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'scrollbar module must carry no animation');

// PAGE wires the exact rules on the existing scroll selectors
for (const sel of [
  '#log,.tc-room-list{scrollbar-width:thin;scrollbar-color:var(--tc-border) var(--tc-surface);scrollbar-gutter:stable}',
  '#log::-webkit-scrollbar,.tc-room-list::-webkit-scrollbar{width:var(--tc-space-2);height:var(--tc-space-2)}',
  '#log::-webkit-scrollbar-track,.tc-room-list::-webkit-scrollbar-track{background:var(--tc-surface);border-radius:var(--tc-radius-pill)}',
  '#log::-webkit-scrollbar-thumb,.tc-room-list::-webkit-scrollbar-thumb{background:var(--tc-border);border:2px solid var(--tc-surface);border-radius:var(--tc-radius-pill)}',
  '#log::-webkit-scrollbar-thumb:hover,.tc-room-list::-webkit-scrollbar-thumb:hover{background:var(--tc-text-muted)}',
  '@media(forced-colors:active){#log,.tc-room-list{scrollbar-color:currentColor Canvas}#log::-webkit-scrollbar-track,.tc-room-list::-webkit-scrollbar-track{background:Canvas}#log::-webkit-scrollbar-thumb,.tc-room-list::-webkit-scrollbar-thumb{background:currentColor;border-color:Canvas}}'
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// every token the wired rules use is defined in PAGE :root
// and is a real tokens.css token
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-border', '--tc-surface', '--tc-space-2',
                   '--tc-radius-pill', '--tc-text-muted']) {
  assert(tokens.includes(tok + ':'),
    'token not in tokens.css: ' + tok);
  assert(root[1].includes(tok + ':'),
    'token used but not defined in PAGE: ' + tok);
}

// markup untouched: pinned log div and room-list section,
// no tc-scroll-region class smuggled into markup, log is
// still not a live region
assert(page.includes('<div id=log>'), 'pinned #log markup lost');
assert(page.includes("<section class='card tc-room-list' tabindex=0 "),
  'room-list section markup lost');
assert(!page.includes('class=tc-scroll-region') &&
       !page.includes("class='tc-scroll-region") &&
       !page.includes('class="tc-scroll-region'),
  'tc-scroll-region class must not enter markup in this slice');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-scrollbar-ok');
