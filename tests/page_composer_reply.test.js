'use strict';
/* PAGE composer-reply wiring guard (ui-02): design-03 staged
   src/design/composer-reply.css is now wired into the live PAGE
   in teamserver.c, on the existing tc-reply-bar element (extra
   classes, same behaviour). This guard pins that the wiring is
   real (classes in markup + selectors in PAGE style + every
   token used defined in PAGE and known to tokens.css), that
   ui-01 PAGE accessibility wiring survives, and that golden
   page markers are unchanged. Static guard only; CI is judge.
   Colour tokens alias the PAGE palette until tokens.css itself
   loads; spacing/radius/font/tap/motion match tokens.css.
   PAGE keeps #replybar as mount point inside the composer row,
   so the staged child :has wrap rule is a descendant :has here. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/composer-reply.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

// golden contract untouched: all page markers still served
for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// live markup carries the staged classes alongside reply-bar ones
assert(page.includes('<div class="tc-reply-bar tc-composer-reply" ' +
  'role="status" data-reply-to="'),
  'reply strip missing tc-composer-reply class');
assert(page.includes('class="tc-reply-bar__cancel ' +
  'tc-composer-reply-clear" data-action="cancel-reply"'),
  'cancel button missing tc-composer-reply-clear class');
assert(page.includes("<div class='row tc-composer'>" +
  '<div id=replybar></div>'),
  'replybar mount point not inside composer row');

// PAGE style wires the staged selectors, incl. wrap/focus/media
for (const sel of ['.tc-composer:has(.tc-composer-reply){flex-wrap:wrap}',
                   '.tc-composer-reply{display:flex;flex:1 1 100%',
                   '.tc-composer-reply-clear{',
                   '.tc-composer-reply-clear:focus-visible{',
                   '#replybar:empty{display:none}']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
for (const decl of ['font-variant-numeric:tabular-nums',
                    'overflow-wrap:anywhere',
                    'min-height:var(--tc-tap-min)',
                    'min-width:var(--tc-tap-min)',
                    'border-inline-start:3px solid var(--tc-accent)',
                    '@media(max-width:560px)',
                    'prefers-reduced-motion:reduce',
                    'forced-colors:active']) {
  assert(page.includes(decl), 'PAGE CSS missing ' + decl);
}
// staged file still defines the same contract (no drift by copy)
for (const cls of ['tc-composer-reply', 'tc-composer-reply-clear']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
}

// every token PAGE composer-reply rules use is defined in PAGE
// :root and is a real tokens.css token name (no invented tokens)
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const m of page.matchAll(/var\((--tc-[a-z0-9-]+)\)/g)) {
  assert(root[1].includes(m[1] + ':'),
    'token used but not defined in PAGE: ' + m[1]);
  assert(tokens.includes(m[1] + ':'),
    'token not in tokens.css: ' + m[1]);
}

// behaviour identical: cancel clears, send posts reply_to,
// agent/quote still escaped, cancel still named
assert(page.includes("function clearReply(){replyTo=0;replybar.innerHTML='';updateCount()}"),
  'clearReply behaviour changed');
assert(page.includes('reply_to:replyTo'), 'send must still post reply_to');
assert(page.includes('aria-label="Cancel reply to message '),
  'cancel aria-label missing');
assert(page.includes('esc(a)') && page.includes('esc(m.b)'),
  'reply bar escaping lost');

// ui-01 accessibility wiring intact after this slice
assert(page.includes('<label>Name <input id=agent'),
  'agent input lost its visible label');
assert(page.includes("id=body aria-label='Message'"),
  'composer input lost accessible name');
assert(page.includes(`(n==room?' aria-current="true"':'')`),
  'current room is not aria-current');
assert(page.includes('<button type="button" class="rep tc-msg__action ' +
  'tc-msg__action--reply" ' +
  `aria-label="Reply to message '+m.id+' from '+esc(m.a)+'"`),
  'reply button accessible name missing');
assert(page.includes("<button type=button class='send tc-composer-send' onclick=send()>"),
  'send button type missing');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-composer-reply-ok');
