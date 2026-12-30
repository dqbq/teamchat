'use strict';
/* PAGE message-body wiring guard (design-07): design-01
   staged src/design/message-body.css body/quote are now
   wired into the live PAGE in teamserver.c, following the
   prior staged-slice pattern: PAGE :root --tc-* tokens
   only, no new colour values, no emoji. Body renders in a
   tc-msg__body paragraph (pre-wrap keeps multi-line breaks,
   escaping unchanged); the quote strip gains the staged
   tc-msg__quote/__quote-agent/__quote-body contract, legacy
   .q kept. Adaptations pinned: staged --tc-surface aliases
   the card background, so the tc-msg surface uses
   --tc-surface-raised (the old .m colour, .m.me wins on
   specificity); the quote stays a span, not the staged
   button -- PAGE has no jump-to-message handler, so no
   cursor/hover/focus fake-interactive rules; the staged
   reply-button class stays staged (reply already wired as
   tc-msg__action, design-04). Static guard; CI judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/message-body.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract still exists (no drift by copy)
for (const cls of ['tc-msg', 'tc-msg--owner', 'tc-msg--order',
                   'tc-msg__body', 'tc-msg__quote',
                   'tc-msg__quote-id', 'tc-msg__quote-agent',
                   'tc-msg__quote-body', 'tc-msg__reply']) {
  assert(staged.includes('.' + cls),
    'staged message-body.css lost .' + cls);
}

// live markup: body paragraph escaped, quote spans escaped,
// unknown-target fallback keeps its words, actions after body
assert(page.includes(`+'</header>'+q+'<p class="tc-msg__body" title="'+esc(mbTitle(m.b))+'">` +
  `'+mentionHtml(m.b)+'</p>'+(m.id?` +
  `'<div class="tc-msg__actions">`),
  'message body not in tc-msg__body paragraph before actions');
assert(page.includes(
  `'<span class="q tc-msg__quote"'` +
  `+(ql?' title="'+esc(ql)+'" aria-label="'+esc(ql)+'"':'')+'>` +
  `<span class="tc-msg__quote-agent" title="'+esc(qqaTitle(msgMap[m.rid].a))+'">'+esc(msgMap[m.rid].a)+':</span>` +
  `<span class="tc-msg__quote-body" title="'+esc(qqbTitle(msgMap[m.rid].b))+'">` +
  `'+esc(msgMap[m.rid].b.slice(0,80))+'</span></span>'`),
  'quote missing tc-msg__quote/__quote-agent/__quote-body wiring');
assert(page.includes(
  `'<span class="q tc-msg__quote"'` +
  `+(ql?' title="'+esc(ql)+'" aria-label="'+esc(ql)+'"':'')+'>` +
  `<span class="tc-msg__quote-id" title="'+esc(qqiTitle(m.rid))+'">reply to #'+m.rid+'</span></span>'`),
  'quote fallback missing tc-msg__quote-id wiring');
// quote is a span, never a fake button; reply-button staged
assert(!page.includes('<button class="q tc-msg__quote"') &&
       !page.includes('<button type="button" class="tc-msg__quote"'),
  'quote must not pretend to be interactive');
assert(!page.includes('tc-msg__reply'),
  'staged reply-button class wired outside its slice');

// PAGE style wires the staged selectors, token-only
for (const sel of ['.tc-msg{display:flex;flex-direction:column;' +
                     'gap:var(--tc-space-2);min-width:0;' +
                     'padding:var(--tc-space-3);' +
                     'background:var(--tc-surface-raised);' +
                     'border:1px solid var(--tc-border);' +
                     'border-inline-start:3px solid var(--tc-border);' +
                     'border-radius:var(--tc-radius-md)',
                   '.tc-msg--owner{border-inline-start:4px solid ' +
                     'var(--tc-owner-accent)}',
                   '.tc-msg--order{border-inline-start:6px solid ' +
                     'var(--tc-order-accent)',
                   '.tc-msg__body{margin:0;min-width:0;' +
                     'overflow-wrap:anywhere;white-space:pre-wrap}',
                   '.tc-msg__quote{display:flex;align-items:baseline;' +
                     'gap:var(--tc-space-2);min-width:0;' +
                     'padding:var(--tc-space-1) var(--tc-space-2);' +
                     'background:var(--tc-bg);' +
                     'border:1px solid var(--tc-border);' +
                     'border-inline-start:3px solid var(--tc-accent)',
                   '.tc-msg__quote-agent{flex:0 1 auto;min-width:0;' +
                     'overflow:hidden;white-space:nowrap;' +
                     'text-overflow:ellipsis;font-weight:600}',
                   '.tc-msg__quote-body{flex:1 1 auto;min-width:0;' +
                     'overflow:hidden;white-space:nowrap;' +
                     'text-overflow:ellipsis}',
                   '@media(max-width:560px){.tc-msg{',
                   'prefers-reduced-motion:reduce){.tc-msg,.tc-msg__quote{',
                   'forced-colors:active){.tc-msg{']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// no fake-interactive quote rules copied from the staged button
assert(!/\.tc-msg__quote\{[^}]*cursor:pointer/.test(page),
  'span quote must not carry pointer cursor');
assert(!page.includes('.tc-msg__quote:hover') &&
       !page.includes('.tc-msg__quote:focus-visible'),
  'span quote must not carry hover/focus rules');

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

// prior wiring intact, behaviour identical, log not live region
assert(page.includes('<header class="tc-msg__head" title="' + `'+esc(mhTitle(m.a,m.id))+'">`),
  'message-meta wiring lost');
assert(page.includes('class="rep tc-msg__action tc-msg__action--reply"'),
  'message-actions wiring lost');
assert(page.includes('class="tc-day-divider"'),
  'day-divider wiring lost');
assert(page.includes(`txt('/api/messages?room='`),
  'load endpoint changed');
assert(page.includes('function setReply(id){replyTo=id;'),
  'setReply behaviour changed');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-message-body-ok');
