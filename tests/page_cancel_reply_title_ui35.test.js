'use strict';
/* PAGE cancel-reply-title wiring
   guard (ui-35): src/ui/
   components/cancel-reply-
   title-ui35.js wired into PAGE.
   ui-22 titled the reply button
   and ui-34 the Send button, but
   the reply bar Cancel button
   showed nothing on hover, so
   which reply it would drop was
   only in its aria-label. PAGE
   now puts the label only in the
   Cancel button title; visible
   button, aria-label, CSS and
   layout unchanged (owner #1566
   design gate). Static guard +
   pure units; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/cancel-reply-title-ui35.js', 'utf8');
const cr = require(
  '../src/ui/components/cancel-reply-title-ui35.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: exact title, malformed target no title
assert.strictEqual(cr.cancelReplyTitle(7, 'ui-34'),
  'Cancel reply to message #7 from ui-34');
assert.strictEqual(cr.cancelReplyTitle(1, 'you'),
  'Cancel reply to message #1 from you');
for (const bad of [[0, 'x'], [-1, 'x'], [1.5, 'x'], ['7', 'x'],
                   [NaN, 'x'], [null, 'x'], [undefined, 'x'],
                   [7, ''], [7, null], [7, undefined], [7, 9]]) {
  assert.strictEqual(cr.cancelReplyTitle(bad[0], bad[1]), '',
    'bad target must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'cancel-reply-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// Cancel button title, aria-label contract intact
assert(page.includes(
  "function crTitle(id,a){return id>0&&a?" +
  "'Cancel reply to message #'+id+' from '+a:''}"),
  'PAGE crTitle must mirror the module');
assert(page.includes(
  'class="tc-reply-bar__cancel tc-composer-reply-clear" ' +
  'data-action="cancel-reply" ' +
  'aria-label="Cancel reply to message \'+id+\' from \'+esc(a)+\'" ' +
  'title="\'+esc(crTitle(id,a))+\'" ' +
  'onclick="clearReply()">Cancel</button>'),
  'cancel button must carry crTitle title, aria-label intact');
// reply lifecycle untouched: setReply/clearReply as before
assert(page.includes(
  'function clearReply(){replyTo=0;replybar.innerHTML=\'\';' +
  'updateCount()}'),
  'clearReply contract must stay intact');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-cancel-reply-title'),
  'new visible cancel-reply-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-cancel-reply-title-ui35-ok');
