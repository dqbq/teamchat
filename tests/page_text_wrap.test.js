'use strict';
/* PAGE text-wrap wiring guard (design-18, opinion
   1431, pivot 1442): src/design/text-wrap.css wired
   into PAGE. Long verdict/order bodies could end in a
   single orphan word; .tc-msg__body now asks for
   text-wrap: pretty. Keyword-only, no markup,
   behaviour or polling change; no animation. Static
   guard; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/text-wrap.css', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// staged contract exists, keyword-only, no animation, no emoji
for (const sel of ['.tc-msg__body {',
                   'text-wrap: pretty;']) {
  assert(staged.includes(sel), 'staged css missing ' + sel);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(staged),
  'staged text-wrap.css must carry no raw hex');
assert(!/animation\s*:|transition\s*:/.test(staged),
  'text-wrap module must carry no animation');
assert(!/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/u.test(staged),
  'text-wrap module must carry no emoji');
// pretty wrapping must not replace the body contract:
// authored breaks and long-token breaking stay pinned
assert(page.includes(
  '.tc-msg__body{margin:0;min-width:0;overflow-wrap:anywhere;' +
  'white-space:pre-wrap}'),
  'message-body contract changed; recheck text-wrap layer');

// PAGE wires the exact rule, once, after focus-scroll, inside <style>
const rule = '.tc-msg__body{text-wrap:pretty}';
assert(page.includes(rule), 'PAGE CSS missing text-wrap rule');
assert(page.split(rule).length === 2,
  'PAGE CSS duplicated text-wrap rule');
assert(page.indexOf(rule) >
       page.indexOf('#log,.tc-room-list{scroll-padding:var(--tc-space-2)}'),
  'text-wrap rule must follow the focus-scroll layer');
assert(page.indexOf(rule) < page.indexOf('</style>'),
  'text-wrap rule must stay inside the style block');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(rule),
  'design-18 PAGE rule must not add raw hex');

// markup untouched: skip link first, composer and log pinned
assert(page.includes('</style><a class=tc-skip-link href=#body>'),
  'skip link must stay first after style');
assert(page.includes("<input id=body aria-label='Message'"),
  'pinned composer input markup lost');
assert(page.includes('<div id=log>'), 'pinned #log markup lost');

console.log('page-text-wrap-ok');
