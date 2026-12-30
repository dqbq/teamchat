'use strict';
/* PAGE log-refresh wiring guard (ui-05):
   src/ui/components/log-refresh.js wired into PAGE
   load(). The 3s poll used to reassign log.innerHTML
   wholesale even when messages were unchanged, wiping
   a text selection being copied (verdict, commit hash)
   and dropping keyboard focus from a reply button.
   Now unchanged rendered HTML keeps the live DOM;
   changed HTML renders exactly as before. A
   skeleton/error placeholder always renders over, so
   error recovery or a room switch cannot stick on
   the placeholder when the HTML matches an older
   render. Polling, scroll, pill and skeleton hooks
   untouched. Static guard + pure-module units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/log-refresh.js', 'utf8');
const logRefresh = require('../src/ui/components/log-refresh.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: identical HTML keeps the live DOM
assert.strictEqual(logRefresh.decideLogRefresh(
  { previousHtml: '<div>a</div>', nextHtml: '<div>a</div>' }), 'keep');
assert.strictEqual(logRefresh.decideLogRefresh(
  { previousHtml: '', nextHtml: '' }), 'keep');
// any change renders: new message, room, empty state
assert.strictEqual(logRefresh.decideLogRefresh(
  { previousHtml: '<div>a</div>', nextHtml: '<div>a</div><div>b</div>' }),
  'render');
assert.strictEqual(logRefresh.decideLogRefresh(
  { previousHtml: '<div>a</div>', nextHtml: '' }), 'render');
// nothing rendered yet always renders
for (const previousHtml of [null, undefined, 0, {}]) {
  assert.strictEqual(logRefresh.decideLogRefresh(
    { previousHtml, nextHtml: '<div>a</div>' }), 'render',
    'first render must not be skipped');
}
// placeholder always renders over, even on identical HTML:
// error recovery / room switch must not stick
assert.strictEqual(logRefresh.decideLogRefresh(
  { previousHtml: '<div>a</div>', nextHtml: '<div>a</div>',
    showingPlaceholder: true }), 'render');
// a bad next render never blanks the current log
for (const nextHtml of [null, undefined, 0, {}]) {
  assert.strictEqual(logRefresh.decideLogRefresh(
    { previousHtml: '<div>a</div>', nextHtml }), 'keep',
    'non-string nextHtml must keep the log');
}
assert.strictEqual(logRefresh.decideLogRefresh(null), 'keep');
assert.strictEqual(logRefresh.decideLogRefresh(), 'keep');
assert(!/[^\x00-\x7F]/.test(renderer),
  'log-refresh module must stay ASCII, no emoji');

// PAGE wiring mirrors the module decision over real state
assert(page.includes('let lastLogHtml=null;'),
  'PAGE must cache the last rendered log HTML');
assert(page.includes('let nextLogHtml=(()=>{'),
  'load() must render to a candidate, not straight to DOM');
assert(!page.includes('log.innerHTML=(()=>{'),
  'load() must not wholesale-reassign log.innerHTML');
assert(page.includes(
  "if(nextLogHtml!=lastLogHtml||" +
  "log.querySelector('[data-state=loading]')||" +
  "log.querySelector('[data-state=error]'))" +
  '{lastLogHtml=nextLogHtml;log.innerHTML=nextLogHtml}'),
  'PAGE must render only on change or over a placeholder');

// prior wiring intact: skeleton hook, pill/scroll, polling
assert(page.includes(
  "if(logRoom!=room&&!log.querySelector('[data-state=loading]')&&" +
  "!log.querySelector('[data-state=error]'))" +
  '{msgMap={};log.innerHTML=skeletonHtml()}'),
  'skeleton hook must stay intact');
assert(page.includes('renderPill();if(near&&(!document.hidden||ownSend||!sameRoom))log.scrollTop=log.scrollHeight'),
  'pill/scroll tail of load() must stay intact');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact');
assert(page.includes('<div id=log>'), 'pinned #log markup lost');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-log-refresh-ok');
