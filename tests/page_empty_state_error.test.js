'use strict';
/* PAGE empty-state error wiring guard (design-10):
   empty-state.css --error + __action (design-05 staged,
   renderer design-02) wired into the PAGE message log,
   completing the contract page_empty_state.test.js left
   staged. txt() now returns null on fetch failure/non-ok
   (legacy 'not found' body still ''), so a failed load no
   longer looks like an empty room, and Retry is a real
   button calling load(). Adaptations pinned: a failed 3s
   poll keeps messages already on screen for this room
   (stale log, no flicker); the error state renders only
   when this room has no messages shown and is not
   re-rendered while already shown, so Retry keeps
   keyboard focus across polls; no role=alert/aria-live
   on the wholesale re-rendered log; side panels keep
   their compact .empty fallback. Static guard; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/empty-state.css', 'utf8');
const renderer = fs.readFileSync('src/design/empty-state.js', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract still exists, PAGE wires the error subset
for (const cls of ['tc-empty-state--error', 'tc-empty-state__action']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
  assert(page.includes('.' + cls), 'PAGE CSS missing .' + cls);
  assert(page.includes(cls), 'PAGE markup missing ' + cls);
}
for (const sel of [
  '.tc-empty-state--error .tc-empty-state__icon' +
    '{color:var(--tc-order-accent)}',
  '.tc-empty-state__action{flex:0 0 auto;' +
    'min-width:var(--tc-tap-min);' +
    'min-height:var(--tc-tap-min);' +
    'margin-top:var(--tc-space-2);' +
    'padding:var(--tc-space-1) var(--tc-space-4);' +
    'color:var(--tc-text);' +
    'background:var(--tc-surface-raised);' +
    'border:1px solid var(--tc-border);' +
    'border-radius:var(--tc-radius-sm)',
  '.tc-empty-state__action:hover{background:var(--tc-surface)}',
  '.tc-empty-state__action:focus-visible{' +
    'outline:2px solid var(--tc-focus-ring);outline-offset:2px}',
  '@media(max-width:560px){.tc-empty-state__action{width:100%}}',
  '@media(prefers-reduced-motion:reduce)' +
    '{.tc-empty-state__action{transition:none}}',
  '.tc-empty-state--error .tc-empty-state__icon{color:CanvasText}',
  '.tc-empty-state__action{border-color:ButtonText}',
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// every token the wired rules use is a real tokens.css token
// and defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-order-accent', '--tc-tap-min', '--tc-space-1',
                   '--tc-space-2', '--tc-space-4', '--tc-text',
                   '--tc-surface', '--tc-surface-raised', '--tc-border',
                   '--tc-radius-sm', '--tc-font-sans',
                   '--tc-font-size-md', '--tc-focus-ring',
                   '--tc-motion-badge']) {
  assert(tokens.includes(tok + ':'),
    'token not in tokens.css: ' + tok);
  assert(root[1].includes(tok + ':'),
    'token used but not defined in PAGE: ' + tok);
}

// failure is a real signal now, not swallowed into ''
assert(page.includes(
  "if(t=='not found')return '';return r.ok?t:null}catch(e){return null}"),
  'txt() must return null on failure/non-ok, legacy not-found kept');
assert(!page.includes("catch(e){return ''}"),
  'txt() still swallows fetch failures into empty string');
// side panels keep their compact fallback on failure
for (const call of ["await txt('/api/rooms')||''",
                    "await txt('/api/agents')||''",
                    "await txt('/api/tasks?room='+" +
                      "encodeURIComponent(tasksRoom))||''"]) {
  assert(page.includes(call), 'side-panel fallback missing: ' + call);
}

// error branch: only on a real failure, only when this room
// has no messages on screen, never re-rendered over itself
// (Retry focus survives polls), and it returns before the
// success render so a failure cannot wipe the log
const errAt = page.indexOf('if(t===null){');
const msAt = page.indexOf('let ms=t.split(');
assert(errAt > 0 && msAt > errAt,
  'error branch must precede the success message render');
assert(page.includes(
  'if((logRoom!=room||!Object.keys(msgMap).length)&&' +
  "!log.querySelector('[data-state=error]'))"),
  'error render guard (room/messages/focus) missing');
assert(page.includes('logRoom=room;msgMap={};'),
  'successful load must record which room the log shows');
assert(page.includes("(tt||'').split("),
  'message-times failure must not crash load()');

// error markup: renderer icon, words first, real Retry
assert(page.includes(
  '<div class="tc-empty-state tc-empty-state--error" ' +
  'data-state="error">'), 'error state markup missing');
assert(page.includes('d="M12 4 21 19.5H3z"') &&
       renderer.includes('M12 4 21 19.5H3z'),
  'error icon path not the renderer path');
assert(page.includes('<p class="tc-empty-state__title">' +
  'Could not load messages</p>'), 'error title missing');
assert(page.includes(
  '<button type="button" class="tc-empty-state__action" ' +
  'data-action="retry-load" ' +
  'aria-label="\'+esc(rlTitle(\'error\'))+\'" ' +
  'title="\'+esc(rlTitle(\'error\'))+\'" ' +
  'onclick="load()">Retry</button>'),
  'Retry action must be a real button calling load()');

// prior states and honest limits intact
assert(page.includes("tc-empty-state--loading' data-state=loading"),
  'loading state lost');
assert(page.includes('tc-empty-state--empty" data-state="empty">'),
  'empty state lost');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered log');
assert(page.includes("txt('/api/messages?room='"),
  'messages endpoint changed');

console.log('page-empty-state-error-ok');
