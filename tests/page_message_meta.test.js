'use strict';
/* PAGE message-meta wiring guard (design-11): design-11 staged
   src/design/message-meta.css (#742) is now wired into the live
   PAGE in teamserver.c, following ui-02 composer-reply /
   design-08 room-list / design-07 task-panel / design-10
   room-row pattern. Message rows keep .m/.me/.ord, escaping,
   quote and reply button; agent/id render in the staged
   tc-msg__head/__agent/__id contract. Adaptations pinned here:
   --owner is wired to the reserved owner name "you" (real API
   data, not the .me self signal) and --tc-owner-accent aliases
   the existing .m.me agent green, no new colour values;
   body/quote classes were unwired then; design-07 wired
   them from message-body.css (guarded by
   tests/page_message_body.test.js), reply-button class
   still staged. Static guard; CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/message-meta.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup: row carries tc-msg, owner only for the reserved
// owner name, order only with the existing ord signal, agent/id
// in the staged head spans, legacy .a kept on the agent span
assert(page.includes(`'<div class="m tc-msg'` +
  `+(m.a==agent.value?' me':'')` +
  `+(m.a=='you'?' tc-msg--owner':'')` +
  `+(m.b.includes('@brainGAS')?' ord tc-msg--order':'')`),
  'message row missing tc-msg/--owner/--order wiring');
assert(page.includes('<header class="tc-msg__head" title="' + `'+esc(mhTitle(m.a,m.id))+'">` +
  `<span class="a tc-msg__agent" title="'+` +
  `esc(maTitle(m.a,m.id))+'">`),
  'agent not in tc-msg__head/__agent spans');
assert(page.includes(`'<span class="tc-msg__id" title="'+` +
  `esc(miTitle(m.id))+'">#'+m.id+'</span>'`),
  'message id not in titled tc-msg__id span (ui-45)');
// reply-button class stays staged (body/quote wired by
// design-07 in its own slice, not half-wired here)
for (const cls of ['tc-msg__reply']) {
  assert(!page.includes(cls), cls + ' wired outside its own slice');
}

// PAGE style wires the staged selectors
for (const sel of ['.tc-msg__head{display:flex;align-items:baseline',
                   '.tc-msg__agent{flex:0 1 auto;min-width:0;' +
                     'overflow:hidden;white-space:nowrap;' +
                     'text-overflow:ellipsis;font-weight:600}',
                   '.tc-msg--owner .tc-msg__agent{' +
                     'color:var(--tc-owner-accent)}',
                   '.tc-msg--order .tc-msg__agent{' +
                     'color:var(--tc-order-accent)}',
                   '.tc-msg__id{flex:0 0 auto;' +
                     'color:var(--tc-text-muted);' +
                     'font-variant-numeric:tabular-nums;' +
                     'white-space:nowrap}']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
for (const decl of ['@media(max-width:560px){.tc-msg__head{',
                    'prefers-reduced-motion:reduce){.tc-msg__head{',
                    'forced-colors:active){.tc-msg__head,']) {
  assert(page.includes(decl), 'PAGE CSS missing ' + decl);
}
// staged file still defines the same contract (no drift by copy)
for (const cls of ['tc-msg__head', 'tc-msg__agent', 'tc-msg__id',
                   'tc-msg--owner', 'tc-msg--order']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}

// every token PAGE rules use is defined in PAGE :root and is a
// real tokens.css token name (no invented tokens)
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
  assert(tokens.includes(m[1] + ':'),
    'token not in tokens.css: ' + m[1]);
}
assert(root[1].includes('--tc-owner-accent:#7fe3a8'),
  'owner-accent must alias the existing .m.me agent green');

// behaviour identical: endpoint, escaping, reply button aria and
// handler, quote; prior wiring intact, log not a live region
assert(page.includes(`txt('/api/messages?room='`),
  'load endpoint changed');
assert(page.includes(`class="rep tc-msg__action tc-msg__action--reply" ` +
  `aria-label="Reply to message '+m.id+` +
  `' from '+esc(m.a)+'" title="'+esc(rTitle(m.a,m.b))+'" onclick=setReply('+m.id+')>reply</button>`),
  'reply button aria/handler lost');
assert(page.includes('<label>Name <input id=agent'),
  'agent input lost its visible label');
assert(page.includes('<div class="tc-reply-bar tc-composer-reply" '),
  'composer-reply wiring lost');
assert(page.includes("<section class='card tc-room-list'"),
  'room-list wiring lost');
assert(page.includes('<div id=tasks class=tc-task-panel title=\'Task panel: 0 orders, 0 tasks\'>'),
  'task-panel wiring lost');
assert(page.includes('class="room tc-room-row'),
  'room-row wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-message-meta-ok');
