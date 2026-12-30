'use strict';
/* PAGE mention-title
   wiring guard (ui-63):
   src/ui/components/mention-
   title-ui63.js wired into
   PAGE. ui-19 highlighted
   each @name mention in the
   body, but the
   tc-msg__mention span
   carried no title, so
   hover on @brainGAS or an
   @agent handoff never
   spelled out that the name
   is the mentioned
   addressee. PAGE now puts
   the label only in the
   mention span title;
   visible text, CSS and
   layout unchanged (owner
   #1566 design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/mention-title-ui63.js', 'utf8');
const mm = require(
  '../src/ui/components/mention-title-ui63.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid mentions, malformed inputs
assert.strictEqual(mm.mentionTitle('@brainGAS'),
  'Mention: @brainGAS');
assert.strictEqual(mm.mentionTitle('@ui-63'),
  'Mention: @ui-63');
assert.strictEqual(mm.mentionTitle('@a'),
  'Mention: @a');
for (const bad of ['', '@', '@-x', '@x-', '@x y', 'ui-63',
                   '@@ui-63', '@ui.63', 63, null,
                   undefined, {}, [], true]) {
  assert.strictEqual(mm.mentionTitle(bad), '',
    'malformed mention must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'mention-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// mention span title, visible text intact
assert(page.includes(
  "function mmTitle(x){return typeof x=='string'" +
  "&&/^@[A-Za-z0-9](?:[A-Za-z0-9_-]*[A-Za-z0-9])?$/.test(x)" +
  "?'Mention: '+x:''}"),
  'PAGE mmTitle must mirror the module');
assert(page.includes(
  '<span class="tc-msg__mention" title="' +
  "'+esc(mmTitle(m[2]))+'\">'+esc(m[2])+'</span>'"),
  'mention span must carry mmTitle title beside its text');
assert(!page.includes('.tc-msg__mention-title'),
  'new visible mention-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-mention-title-ui63-ok');
