'use strict';
/* PAGE task-section-heading-
   title wiring guard (ui-55):
   src/ui/components/task-
   section-heading-title-
   ui55.js wired into PAGE.
   ui-44 titled the section
   count span and ui-54 the
   task text, but the
   tc-task-panel__title
   heading carried no title,
   so hover never spelled out
   that the heading names a
   task section. PAGE now puts
   the label only in the
   heading title; visible
   heading, CSS and layout
   unchanged (owner #1566
   design gate). Static guard
   + pure units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/task-section-heading-title-ui55.js', 'utf8');
const tsh = require(
  '../src/ui/components/task-section-heading-title-ui55.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid headings, malformed inputs
assert.strictEqual(tsh.taskSectionHeadingTitle('Owner orders'),
  'Task section: Owner orders');
assert.strictEqual(tsh.taskSectionHeadingTitle(' Engineer tasks '),
  'Task section: Engineer tasks');
for (const bad of ['', '   ', 0, 1, null, undefined,
                   {}, [], true]) {
  assert.strictEqual(tsh.taskSectionHeadingTitle(bad), '',
    'malformed heading must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'task-section-heading-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// heading title, visible heading intact
assert(page.includes(
  "function tshTitle(x){return typeof x=='string'" +
  "&&x.trim()?'Task section: '+x.trim():''}"),
  'PAGE tshTitle must mirror the module');
assert(page.includes(
  "'<h4 class=\"tc-task-panel__title\" title=\"'" +
  "+esc(tshTitle(title))+'\">'+title+'</h4>'"),
  'section heading must carry tshTitle title beside its text');
assert(!page.includes('.tc-task-section-heading-title'),
  'new visible task-section-heading-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-task-section-heading-title-ui55-ok');
