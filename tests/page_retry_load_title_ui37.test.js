'use strict';
/* PAGE retry-load-title wiring
   guard (ui-37): src/ui/
   components/retry-load-title-
   ui37.js wired into PAGE.
   ui-34 titled Send, ui-35
   Cancel, ui-36 the pill, but
   the error-state Retry button
   had neither title nor
   aria-label and never said
   what it retries. PAGE now
   puts the label only in the
   Retry button title and
   aria-label; visible button,
   CSS and layout unchanged
   (owner #1566 design gate).
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/retry-load-title-ui37.js', 'utf8');
const rl = require(
  '../src/ui/components/retry-load-title-ui37.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: only error earns the retry label
assert.strictEqual(rl.retryLoadTitle('error'),
  'Retry loading messages');
for (const bad of ['loading', 'empty', 'ready', '', 'ERROR',
                   null, undefined, 0, 1, {}, []]) {
  assert.strictEqual(rl.retryLoadTitle(bad), '',
    'non-error state must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'retry-load-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// Retry button title + aria-label, load() intact
assert(page.includes(
  "function rlTitle(s){return s=='error'?" +
  "'Retry loading messages':''}"),
  'PAGE rlTitle must mirror the module');
assert(page.includes(
  '<button type="button" class="tc-empty-state__action" ' +
  'data-action="retry-load" ' +
  'aria-label="\'+esc(rlTitle(\'error\'))+\'" ' +
  'title="\'+esc(rlTitle(\'error\'))+\'" ' +
  'onclick="load()">Retry</button>'),
  'Retry button must carry rlTitle title + aria-label');
// error state words and lifecycle untouched
assert(page.includes('Could not load messages'),
  'error state title must stay intact');
assert(!page.includes('.tc-retry-load-title'),
  'new visible retry-load-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-retry-load-title-ui37-ok');
