'use strict';
/* PAGE new-messages-pill wiring guard (ui-02):
   new-messages-pill.css (design-06 staged, renderer
   src/ui/components/new-messages-pill.js) wired into PAGE.
   load() already preserved scroll when the reader is
   scrolled up, but arrivals below the fold were silent;
   the pill counts genuinely new message ids on same-room
   polls. Adaptations pinned: mount in-flow below #log
   (not design-04 sticky overlay, never covers message or
   composer); no aria-live (design-10 wholesale re-render
   reason, button aria-label carries the full count);
   PAGE 80px near threshold kept over the pure component
   120px default so autoscroll and pill share one boundary.
   Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/new-messages-pill.css', 'utf8');
const renderer =
  fs.readFileSync('src/ui/components/new-messages-pill.js', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract still exists, PAGE wires every class
for (const cls of ['tc-new-messages-pill',
                   'tc-new-messages-pill__count',
                   'tc-new-messages-pill__label']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
  assert(renderer.includes(cls), 'renderer missing ' + cls);
  assert(page.includes('.' + cls), 'PAGE CSS missing .' + cls);
  assert(page.includes(cls), 'PAGE markup missing ' + cls);
}

// PAGE style wires the staged selectors, token-only
for (const sel of [
  '#newpill{display:flex;justify-content:center;' +
    'margin-top:var(--tc-space-2)}',
  '#newpill:empty{display:none;margin-top:0}',
  '.tc-new-messages-pill{display:inline-flex;align-items:center;' +
    'gap:var(--tc-space-2);min-height:var(--tc-tap-min);' +
    'padding:var(--tc-space-1) var(--tc-space-3);' +
    'background:var(--tc-surface-raised);' +
    'border:1px solid var(--tc-unread-border);' +
    'border-radius:var(--tc-radius-pill);color:var(--tc-text);' +
    'font-family:var(--tc-font-sans);' +
    'font-size:var(--tc-font-size-sm);font-weight:600;' +
    'line-height:1.4;cursor:pointer;' +
    'transition:background var(--tc-motion-badge) ease}',
  '.tc-new-messages-pill:hover{background:var(--tc-surface)}',
  '.tc-new-messages-pill:focus-visible{' +
    'outline:2px solid var(--tc-focus-ring);outline-offset:2px}',
  '.tc-new-messages-pill__count{flex:0 0 auto;' +
    'min-width:var(--tc-space-6);' +
    'padding:var(--tc-badge-padding-block) ' +
    'var(--tc-badge-padding-inline);' +
    'background:var(--tc-unread-bg);' +
    'border:1px solid var(--tc-unread-border);' +
    'border-radius:var(--tc-badge-radius);' +
    'color:var(--tc-unread-fg);' +
    'font-size:var(--tc-badge-font-size);font-weight:700;' +
    'font-variant-numeric:tabular-nums;text-align:center}',
  '.tc-new-messages-pill__label{flex:0 1 auto;min-width:0;' +
    'overflow:hidden;white-space:nowrap;text-overflow:ellipsis}',
  '@media(max-width:560px){.tc-new-messages-pill{' +
    'max-width:calc(100vw - var(--tc-space-6))}}',
  '@media(prefers-reduced-motion:reduce)' +
    '{.tc-new-messages-pill{transition:none}}',
  '.tc-new-messages-pill{background:Canvas;' +
    'border-color:ButtonText;color:CanvasText}',
  '.tc-new-messages-pill__count{background:Canvas;' +
    'border-color:Highlight;color:CanvasText}',
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// every token the wired rules use is a real tokens.css token
// and defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-space-1', '--tc-space-2', '--tc-space-3',
                   '--tc-space-6', '--tc-tap-min', '--tc-surface',
                   '--tc-surface-raised', '--tc-text',
                   '--tc-unread-bg', '--tc-unread-fg',
                   '--tc-unread-border', '--tc-radius-pill',
                   '--tc-badge-radius', '--tc-badge-padding-block',
                   '--tc-badge-padding-inline',
                   '--tc-badge-font-size', '--tc-font-sans',
                   '--tc-font-size-sm', '--tc-focus-ring',
                   '--tc-motion-badge']) {
  assert(tokens.includes(tok + ':'),
    'token not in tokens.css: ' + tok);
  assert(root[1].includes(tok + ':'),
    'token used but not defined in PAGE: ' + tok);
}

// mount sits between log and composer, empty by default
const mountAt = page.indexOf('<div id=newpill></div>');
const logAt = page.indexOf('<div id=log>');
const rowAt = page.indexOf("<div class='row tc-composer'>");
assert(mountAt > logAt && rowAt > mountAt,
  'pill mount must sit below #log, above the composer row');

// state + render: focus survives unchanged-count polls
assert(page.includes(
  "seenMaxId=0,unseenNew=0,pillRoom='',pillShown=-1,forceScroll=0;"),
  'pill state vars missing');
assert(page.includes(
  'function renderPill(){if(pillShown==unseenNew)return;' +
  'pillShown=unseenNew;'),
  'renderPill must skip unchanged count (focus survives polls)');
assert(page.includes("let c=unseenNew>99?'99+':unseenNew;"),
  '99+ count cap missing');
assert(page.includes(
  '\'<button type="button" class="tc-new-messages-pill" ' +
  'data-action="scroll-to-latest" aria-label="\'+c+'),
  'pill must be a real button with full-count aria-label');
assert(page.includes(
  "(unseenNew==1?' new message':' new messages')+', jump to latest\""),
  'singular/plural aria-label missing');
assert(page.includes('onclick=jumpLatest()>'),
  'pill click must jump to latest');
assert(page.includes(
  'function jumpLatest(){unseenNew=0;renderPill();' +
  'log.scrollTop=log.scrollHeight;body.focus()}'),
  'jumpLatest must clear, scroll to bottom, refocus composer');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered page');

// counting: same-room new ids only, baseline on switch/init,
// near-bottom or own send clears, failed poll untouched
assert(page.includes(
  'let near=forceScroll||' +
  'log.scrollHeight-log.scrollTop-log.clientHeight<80,' +
  'ownSend=forceScroll;'),
  'near-bottom must honour own-send forceScroll at 80px');
const errAt = page.indexOf('if(t===null){');
const countAt = page.indexOf('let sameRoom=pillRoom==room;');
assert(errAt > 0 && countAt > errAt,
  'pill counting must run only after the failure branch returns');
assert(page.includes(
  'let maxId=ms.reduce((a,m)=>Math.max(a,m.id||0),0);' +
  'let fresh=(sameRoom&&seenMaxId>0)?' +
  'ms.filter(m=>m.id>seenMaxId).length:0;'),
  'fresh count must be same-room ids past the seen baseline');
assert(page.includes(
  'if(!sameRoom){unseenNew=0;near=true}' +
  'else if(ownSend||(near&&!document.hidden))unseenNew=0;' +
  'else unseenNew+=fresh;'),
  'switch baselines, visible near clears, hidden/scrolled-up accumulate (ui-12)');
assert(page.includes(
  'seenMaxId=sameRoom?Math.max(seenMaxId,maxId):maxId;' +
  'pillRoom=room;'),
  'seen baseline must never move backwards within a room');
assert(page.includes('renderPill();if(near&&(!document.hidden||ownSend||!sameRoom))log.scrollTop=log.scrollHeight'),
  'pill renders before the autoscroll decision applies');
assert(page.includes(
  'if(room==sentRoom){forceScroll=1;body.focus()}load();'),
  'own send must autoscroll in its room (ui-10)');
// ui-07 (ee69bf7) prepended draft save/restore to pick();
// ui-15 moved the pill clear inside the real-switch
// branch (same-room pick preserves unseen). Pin exact prefix.
assert(page.includes(
  'function pick(n){if(n!=room){' +
  'if(body.value)drafts[room]=body.value;else delete drafts[room];' +
  "room=n;body.value=drafts[room]||'';clearReply();unseenNew=0}" +
  'title.textContent=n;title.title=rhTitle(n);' +
  'renderPill();load();'),
  'room switch must clear the old room pill immediately');
assert(page.includes(
  "log.addEventListener('scroll',()=>{if(unseenNew&&" +
  'log.scrollHeight-log.scrollTop-log.clientHeight<80)' +
  '{unseenNew=0;renderPill()}});'),
  'manual scroll to bottom must clear the pill');

console.log('page-new-messages-pill-ok');
