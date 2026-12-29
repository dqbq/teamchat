'use strict';
/* PAGE accessibility wiring guard (ui-01): the live PAGE in
   teamserver.c must expose the same accessible names the pure
   components already promise (room-row aria-current + "Room X,
   current", chat-message "Reply to message N from A", composer
   aria-label "Message"), so screen-reader users are not left with
   placeholder-only inputs and identical "reply" buttons. Distinct
   from design-03/design-04 staged CSS: no CSS, no new classes.
   Golden page-markers are deliberately unchanged -- every marker
   must still be present. Static guard only; CI is the judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');

// golden contract untouched: all page markers still served
for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// every input has an accessible name, not placeholder-only
assert(page.includes('<label>Name <input id=agent'),
  'agent input lost its visible label');
assert(page.includes("id=ownertoken type=password") &&
       page.includes("aria-label='Owner token (if set)'"),
  'owner token input has no accessible name');
assert(page.includes("id=body aria-label='Message'"),
  'composer input has no accessible name');

// room switcher mirrors room-row.js: type, aria-current, named room
assert(page.includes('<button type="button" class="room'),
  'room button type missing');
assert(page.includes(`(n==room?' aria-current="true"':'')`),
  'current room is not aria-current');
assert(page.includes(`aria-label="Room '+esc(n)+(n==room?', current':'')`),
  'room button accessible name missing or unescaped');

// reply buttons mirror chat-message.js: distinct name per message,
// agent escaped (esc also escapes quotes, so the attribute is safe)
assert(page.includes('<button type="button" class="rep tc-msg__action ' +
  'tc-msg__action--reply" ' +
  `aria-label="Reply to message '+m.id+' from '+esc(m.a)+'"`),
  'reply button accessible name missing or unescaped');
assert(!page.includes('<button class=rep onclick'),
  'old unnamed reply button still present');

// send is a plain button, never an implicit form submit
assert(page.includes("<button type=button class='send tc-composer-send' onclick=send()>"),
  'send button type missing');

// deliberate limit: the log re-renders wholesale every poll, so it
// must NOT become a live region (that would re-announce the whole
// history); new-message announcement needs an incremental slice.
assert(!page.includes('id=log role=log') &&
       !page.includes('id=log aria-live'),
  'log must not be a live region while it re-renders wholesale');

console.log('page-accessibility-ok');
