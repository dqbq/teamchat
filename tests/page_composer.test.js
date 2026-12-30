'use strict';
/* PAGE composer wiring guard (design-08): design-11 staged
   src/design/composer.css input/send are now wired into the
   live PAGE in teamserver.c, following the prior staged-slice
   pattern: PAGE :root --tc-* aliases only, no new colour
   values. #body keeps id, aria-label, placeholder and
   Enter-to-send; send keeps .send, type=button and onclick.
   Adaptations pinned: the staged .tc-composer shell (sticky,
   surface, border-top) stays unwired because PAGE .row in the
   card already is the shell; .is-order and the aria-busy
   sending state stay staged -- PAGE has no order mode or
   sending state, none is faked. (Meta/count were staged here
   and are wired by design-11; see page_composer_count.)
   Static guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/composer.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract still exists
for (const cls of ['tc-composer-input', 'tc-composer-send',
                   'tc-composer-meta', 'tc-composer-count']) {
  assert(staged.includes('.' + cls),
    'staged composer.css lost .' + cls);
}

// live markup: staged classes on the real controls, behaviour
// and accessible name unchanged, reply strip mount untouched
assert(page.includes(
  "<div class='row tc-composer'><div id=replybar></div>" +
  "<input id=body aria-label='Message' " +
  "aria-describedby=composercount class=tc-composer-input " +
  "placeholder='message… @brainGAS mention kore order dao'>"),
  'composer input missing tc-composer-input wiring');
assert(page.includes(
  "<button type=button class='send tc-composer-send' " +
  'onclick=send()>Send</button>'),
  'send button missing tc-composer-send wiring');
assert(page.includes(
  "body.addEventListener('keydown',e=>{if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()})"),
  'Enter-to-send behaviour changed');
assert(page.includes('<a class=tc-skip-link href=#body>'),
  'skip link target lost');

// PAGE style wires the staged selectors, token-only, 44px tap
for (const sel of ['.tc-composer-input{flex:1 1 auto;min-width:0;' +
                     'min-height:var(--tc-tap-min);' +
                     'padding:var(--tc-space-2) var(--tc-space-3);' +
                     'color:var(--tc-text);' +
                     'background:var(--tc-surface-raised);' +
                     'border:1px solid var(--tc-border);' +
                     'border-radius:var(--tc-radius-md)',
                   '.tc-composer-input::placeholder{' +
                     'color:var(--tc-text-muted)}',
                   '.tc-composer-input:focus-visible{' +
                     'outline:2px solid var(--tc-focus-ring);' +
                     'outline-offset:1px;' +
                     'border-color:var(--tc-accent)}',
                   '.tc-composer-send{flex:0 0 auto;' +
                     'min-width:var(--tc-tap-min);' +
                     'min-height:var(--tc-tap-min);' +
                     'padding:var(--tc-space-2) var(--tc-space-4);' +
                     'color:var(--tc-bg);' +
                     'background:var(--tc-accent);' +
                     'border:1px solid var(--tc-accent);' +
                     'border-radius:var(--tc-radius-md)',
                   '.tc-composer-send:hover:not(:disabled)' +
                     '{opacity:.88}',
                   '.tc-composer-send:focus-visible{' +
                     'outline:2px solid var(--tc-focus-ring);' +
                     'outline-offset:2px}',
                   '.tc-composer-send:disabled{' +
                     'color:var(--tc-text-muted);' +
                     'background:var(--tc-surface-raised);' +
                     'border-color:var(--tc-border);' +
                     'cursor:not-allowed}',
                   'prefers-reduced-motion:reduce)' +
                     '{.tc-composer-send{transition:none}}',
                   'forced-colors:active){.tc-composer-input,' +
                     '.tc-composer-send{border-color:ButtonText}']) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// every token the new rules use is defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-tap-min', '--tc-space-2', '--tc-space-3',
                   '--tc-space-4', '--tc-text', '--tc-text-muted',
                   '--tc-surface-raised', '--tc-border',
                   '--tc-radius-md', '--tc-font-sans',
                   '--tc-font-size-md', '--tc-focus-ring',
                   '--tc-accent', '--tc-bg', '--tc-motion-badge']) {
  assert(root[1].includes(tok + ':'),
    'token used by composer not in PAGE :root: ' + tok);
}

// scope: shell/order/sending stay staged, not faked;
// meta/count wiring itself is pinned by page_composer_count
assert(page.includes('class=tc-composer-meta') &&
       page.includes('class=tc-composer-count'),
  'meta/count wiring (design-11) lost');
assert(!page.includes('.tc-composer{position:sticky'),
  'staged composer shell wired over the PAGE card shell');
assert(!page.includes('.is-order .tc-composer') &&
       !page.includes('tc-composer is-order'),
  'is-order wired without a real order-mode state');
assert(!page.includes('tc-composer aria-busy') &&
       !page.includes('tc-composer-send" aria-busy'),
  'aria-busy sending state faked on the composer');

// prior wiring intact
assert(page.includes('<div class="tc-reply-bar tc-composer-reply" '),
  'composer-reply wiring lost');
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-composer-ok');
