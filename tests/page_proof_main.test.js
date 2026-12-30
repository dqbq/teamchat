'use strict';
/* PAGE premium main-screen proof piece guard
   (design-22, owner #1566, brainGAS #1573 one proof
   piece + owner verdict gate, leader #1587, opinion
   #1591): src/design/proof-main.css wired into PAGE as
   the final visual layer. Quiet command room identity,
   owner messages sovereign, 72ch engineer measure,
   room active rail, mobile single column. Visual only:
   ui-16 owns composer interaction (#1592), so the
   staged module must carry no composer/input/button
   rules; no markup, behaviour or polling change.
   Token-only, no raw hex, no emoji, no gradients;
   contrast, reduced-motion and forced-colors layers
   present; light scheme stays staged. Static guard;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/proof-main.css', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

for (const sel of [
    '@media screen {',
    'position: sticky;',
    'font-size: var(--tc-font-size-xl);',
    'max-width: 1440px;',
    'border-radius: var(--tc-radius-lg);',
    'box-shadow: var(--tc-shadow-card);',
    '.card .tc-room-header__title {',
    'box-shadow: inset var(--tc-space-1) 0 0 var(--tc-accent);',
    'max-width: min(72ch, 94%);',
    '.tc-msg--owner {',
    'border-inline-start: var(--tc-space-1) solid var(--tc-owner-accent);',
    '.tc-msg--order {',
    'border-inline-start: var(--tc-space-1) solid var(--tc-order-accent);',
    '@media screen and (max-width: 900px) {',
    'grid-template-columns: minmax(0, 1fr);',
    '@media (prefers-contrast: more) {',
    '@media (prefers-reduced-motion: reduce) {',
    '@media (forced-colors: active) {',
    'outline: 2px solid Highlight;']) {
  assert(staged.includes(sel), 'staged proof-main.css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged proof-main.css must carry no raw hex');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'staged proof-main.css must carry no emoji');
assert(!/gradient\(/.test(staged),
  'proof piece must carry no decorative gradients');
assert(!/\.tc-composer|\binput\s*\{|button\.send/.test(staged),
  'proof piece must not touch composer interaction (ui-16 lane)');
assert(!staged.includes('@media print'),
  'proof piece must stay screen-only');

// new tokens registered in tokens.css and PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const decl of ['--tc-radius-lg: 16px',
                    '--tc-font-size-xl: 20px',
                    '--tc-shadow-card: 0 12px 32px']) {
  assert(tokens.includes(decl), 'tokens.css missing ' + decl);
}
for (const decl of ['--tc-radius-lg:16px',
                    '--tc-font-size-xl:20px',
                    '--tc-shadow-card:0 12px 32px rgba(0,0,0,.28)']) {
  assert(root[1].includes(decl), 'PAGE :root missing ' + decl);
}

// PAGE wiring: exact key rules, once, final layer
for (const rule of [
    'header{position:sticky;top:0;z-index:5;',
    '.tc-app-header__title{font-size:var(--tc-font-size-xl);' +
      'font-weight:800;',
    'main{grid-template-columns:var(--tc-sidebar-w) ' +
      'minmax(0,1fr) 300px;',
    '.card{background:var(--tc-surface);' +
      'border:1px solid var(--tc-border);' +
      'border-radius:var(--tc-radius-lg);',
    '.room.on{background:var(--tc-surface-raised);' +
      'border-color:var(--tc-border);' +
      'box-shadow:inset var(--tc-space-1) 0 0 var(--tc-accent);',
    '.m{max-width:min(72ch,94%);',
    '.tc-msg--owner{align-self:stretch;max-width:100%;' +
      'background:var(--tc-surface);' +
      'border-inline-start:var(--tc-space-1) solid ' +
      'var(--tc-owner-accent);',
    '.tc-msg--owner .tc-msg__body{' +
      'font-size:var(--tc-font-size-lg);line-height:1.6}',
    '@media screen and (max-width:900px){' +
      'header{padding:var(--tc-space-3) var(--tc-space-4)}' +
      'main{grid-template-columns:minmax(0,1fr);',
    '@media(prefers-contrast:more){.card h3,' +
      '.tc-app-header__sub,.tc-msg__id{color:var(--tc-text)}}',
    '@media(prefers-reduced-motion:reduce){.room,.m{' +
      'transition:none}}',
    '.room.on{outline:2px solid Highlight;outline-offset:-2px;']) {
  assert(page.includes(rule), 'PAGE CSS missing proof rule ' + rule);
  assert(page.split(rule).length === 2,
    'PAGE CSS duplicated proof rule ' + rule);
}
assert(page.indexOf('header{position:sticky') >
       page.indexOf('.tc-badge--done{border-style:double'),
  'proof layer must follow design-21 badge forced-colors');
assert(page.indexOf('header{position:sticky') <
       page.indexOf('</style>'),
  'proof layer must stay inside the style block');
assert(!page.includes('prefers-color-scheme'),
  'light scheme wired before PAGE base migration');

// behaviour/markup intact: skip link, composer, endpoints
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');
assert(page.includes("<div class='row tc-composer'>"),
  'pinned composer row markup lost');
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');

console.log('page-proof-main-ok');
