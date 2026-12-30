'use strict';
/* PAGE message-actions wiring guard (design-04): design-02
   staged src/design/message-actions.css (#881) is now wired
   into the live PAGE in teamserver.c, following ui-02
   composer-reply / design-08 room-list / design-07
   task-panel / design-10 room-row / design-01 agent-row /
   design-11 message-meta / design-09 task-row pattern.
   The .rep reply button keeps its legacy class, aria-label,
   escaping and setReply handler; it gains the staged
   tc-msg__action/--reply contract inside a tc-msg__actions
   row after the body. Label stays the word reply, never
   colour/icon alone; actions stay visible, no hover-only
   reveal. Body/quote classes stay staged for the design-01
   message-body slice. (Day-divider was staged then;
   design-03 wired it from /api/message-times, guarded by
   tests/page_day_divider.test.js.)
   Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/message-actions.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup: actions row after quote/body, legacy .rep kept,
// staged classes on the button, word label, aria + handler same
assert(page.includes(`+'</header>'+q+'<p class="tc-msg__body" title="'+esc(mbTitle(m.b))+'">` +
  `'+mentionHtml(m.b)+'</p>'+(m.id?` +
  `'<div class="tc-msg__actions">` +
  `<button type="button" class="rep tc-msg__action ` +
  `tc-msg__action--reply" aria-label="Reply to message '+m.id+` +
  `' from '+esc(m.a)+'" title="'+esc(rTitle(m.a,m.b))+'" onclick=setReply('+m.id+')>reply</button>` +
  `</div>':'')+'</div>'`),
  'reply action row missing tc-msg__actions/__action wiring');
// reply-button class stays staged, not half-wired here
// (body/quote landed in design-07's own message-body slice)
for (const cls of ['tc-msg__reply']) {
  assert(!page.includes(cls), cls + ' wired outside its own slice');
}

// PAGE style wires the staged selectors, token-only
for (const sel of ['.tc-msg__actions{display:flex;flex-wrap:wrap;' +
                     'align-items:center',
                   '.tc-msg__action{display:inline-flex;' +
                     'align-items:center;gap:var(--tc-space-1);' +
                     'min-height:var(--tc-tap-min);' +
                     'min-width:var(--tc-tap-min)',
                   'border-radius:var(--tc-radius-pill)',
                   '.tc-msg__action:hover{' +
                     'background:var(--tc-surface-raised);' +
                     'color:var(--tc-text)}',
                   '.tc-msg__action:active{' +
                     'background:var(--tc-surface);' +
                     'color:var(--tc-text)}',
                   '.tc-msg__action:focus-visible{' +
                     'outline:2px solid var(--tc-focus-ring);' +
                     'outline-offset:2px}',
                   '.tc-msg__action--reply{' +
                     'border-color:var(--tc-accent);' +
                     'color:var(--tc-text)}',
                   '.tc-msg__action[aria-pressed=true]{',
                   '.tc-msg__action:disabled{',
                   'cursor:not-allowed',
                   '@media(max-width:560px){.tc-msg__actions{',
                   'prefers-reduced-motion:reduce){.tc-msg__action{',
                   'forced-colors:active){.tc-msg__action{']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// no hover-only reveal: action never painted invisible at rest
assert(!/\.tc-msg__action\{[^}]*opacity:0[;}]/.test(page),
  'hover-only reveal not allowed');
// staged file still defines the same contract (no drift by copy)
for (const cls of ['tc-msg__actions', 'tc-msg__action',
                   'tc-msg__action--reply']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}

// every token PAGE rules use is defined in PAGE :root and is a
// real tokens.css token name (no invented tokens/colours)
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
  assert(tokens.includes(m[1] + ':'),
    'token not in tokens.css: ' + m[1]);
}

// behaviour identical: endpoint, escaping, setReply/clearReply,
// prior wiring intact, log not a live region
assert(page.includes(`txt('/api/messages?room='`),
  'load endpoint changed');
assert(page.includes('function setReply(id){replyTo=id;'),
  'setReply behaviour changed');
assert(page.includes("function clearReply(){replyTo=0;replybar.innerHTML='';updateCount()}"),
  'clearReply behaviour changed');
assert(page.includes('reply_to:replyTo'), 'send must still post reply_to');
assert(page.includes('<header class="tc-msg__head" title="' + `'+esc(mhTitle(m.a,m.id))+'">`),
  'message-meta wiring lost');
assert(page.includes('class="tc-agent-row"'), 'agent-row wiring lost');
assert(page.includes('class="tc-task-row"'), 'task-row wiring lost');
assert(page.includes('<label>Name <input id=agent'),
  'agent input lost its visible label');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-message-actions-ok');
