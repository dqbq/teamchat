\'use strict\';
/* PAGE print wiring guard (design-06):
   src/design/print.css wired into PAGE. Screen PAGE
   is a dark three-column app with a clipped 58vh
   scrolling log; printed as-is, the room lost every
   message outside the scroll viewport and wasted ink
   on dark panels, side columns, composer and identity
   inputs. Print is a reading surface: one column,
   whole loaded log expanded, controls and side
   columns hidden, room title kept, system
   Canvas/CanvasText colours instead of the dark
   screen tokens (no raw hex), messages kept whole
   where they fit a page. No markup, behaviour or
   polling change; module carries no animation and
   the screen look is untouched. Static guard; CI
   judge, no local build. */
const assert = require(\'assert\');
const fs = require(\'fs\');
const page = fs.readFileSync(\'teamserver.c\', \'utf8\').replace(/\\\\"/g, \'"\');
const staged = fs.readFileSync(\'src/design/print.css\', \'utf8\');

for (const marker of fs.readFileSync(\'tests/golden/page-markers.txt\', \'utf8\')
       .split(\'\\n\').filter(Boolean)) {
  assert(page.includes(marker), \'golden page marker lost: \' + marker);
}

// staged contract exists, system colours only, no hex/emoji/animation
for (const sel of [\'@page\', \'margin: 14mm;\', \'@media print\',
                   \'color-scheme: light;\',
                   \'background: Canvas;\', \'color: CanvasText;\',
                   \'main > section:last-child\',
                   \'.tc-composer\', \'.tc-app-header__identity\',
                   \'height: auto;\', \'overflow: visible;\',
                   \'break-inside: avoid;\', \'break-after: avoid;\',
                   \'color: LinkText;\']) {
  assert(staged.includes(sel), \'staged css missing \' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\\b/.test(staged),
  \'staged print.css must use system colours, no raw hex\');
assert(!/animation\\s*:|transition\\s*:/.test(staged),
  \'print module must carry no animation\');
assert(!/[\\u{1F300}-\\u{1FAFF}\\u{2600}-\\u{27BF}]/u.test(staged),
  \'print module must carry no emoji\');
// every staged rule lives inside @media print (or @page):
// nothing may leak into the screen look
assert(staged.indexOf(\'@media print\') <
       staged.indexOf(\'color-scheme: light;\'),
  \'print declarations must stay inside @media print\');

// PAGE wires the exact rules, once each
for (const sel of [
  \'@page{margin:14mm}\',
  \'@media print{:root{color-scheme:light}\',
  \'body,header,.card,.m,.m.me,.item,.tc-order-card,.tc-room-header,.tc-day-divider__label,.tc-msg__quote,.tc-badge{background:Canvas;color:CanvasText}\',
  \'main{display:block;max-width:none;padding:0}\',
  \'.tc-room-list,main>section:last-child,.tc-skip-link,.tc-app-header__identity,.tc-composer,.tc-composer-meta,.tc-send-error,#newpill,.tc-msg__actions,.tc-skeleton{display:none}\',
  \'#log{height:auto;overflow:visible;padding-right:0}\',
  \'.m{max-width:100%;align-self:stretch;border:1px solid CanvasText;break-inside:avoid}\',
  \'.m.ord{border-inline-start:6px solid CanvasText}\',
  \'.tc-day-divider{break-after:avoid;color:CanvasText}\',
  \'a{color:LinkText}}\'
]) {
  assert(page.includes(sel), \'PAGE CSS missing \' + sel);
  assert(page.split(sel).length === 2, \'PAGE CSS duplicated \' + sel);
}
// wired after the autofill layer, inside <style>
assert(page.indexOf(\'@media print{\') >
       page.indexOf(\'.tc-app-header__input:autofill{\'),
  \'print rules must follow the autofill layer\');
assert(page.indexOf(\'@media print{\') < page.indexOf(\'</style>\'),
  \'print rules must stay inside the style block\');

// screen look untouched: the clipped scroll log and the
// three-column grid are still the screen rules
assert(page.includes(\'#log{height:58vh;overflow:auto\'),
  \'screen log rule changed\');
assert(page.includes(\'main{display:grid\'),
  \'screen main grid changed\');
// markup the print selectors rely on is pinned
assert(page.includes("<section class=\'card tc-room-list\'"),
  \'rooms section markup lost\');
assert(page.includes("<div class=\'row tc-composer\'>"),
  \'composer markup lost\');
assert(page.includes(\'</style><a class=tc-skip-link href=#body>\'),
  \'skip link must stay first after style\');

console.log(\'page-print-ok\');
