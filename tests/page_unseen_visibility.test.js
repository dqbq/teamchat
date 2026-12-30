'use strict';
/* PAGE unseen-visibility wiring guard (ui-12):
   src/ui/components/unseen-visibility.js wired
   into PAGE load(). A hidden tab parked at the
   bottom counted as reading, so arrivals on
   another tab cleared unseenNew, autoscrolled
   unseen and never fed the ui-01 title badge;
   on return no pill waited. Now hidden arrivals
   accumulate without autoscroll, baseline and
   own-send still clear and scroll, and becoming
   visible refreshes at once instead of waiting
   out a throttled timer. Static guard plus
   pure-module units; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/unseen-visibility.js', 'utf8');
const guard = require('../src/ui/components/unseen-visibility.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

const base = { sameRoom: true, nearBottom: true, hidden: false,
  ownSend: false, fresh: 2, unseen: 3 };
// visible at the bottom: reading, clear + scroll
assert.deepStrictEqual(guard.decideUnseenArrival(base),
  { unseen: 0, scrollToLatest: true, reason: 'at-bottom' });
// hidden at the bottom: not reading, accumulate,
// no autoscroll -- the ui-12 gap itself
assert.deepStrictEqual(guard.decideUnseenArrival(
  Object.assign({}, base, { hidden: true })),
  { unseen: 5, scrollToLatest: false, reason: 'hidden' });
// hidden with nothing fresh keeps the count
assert.deepStrictEqual(guard.decideUnseenArrival(
  Object.assign({}, base, { hidden: true, fresh: 0 })),
  { unseen: 3, scrollToLatest: false, reason: 'hidden' });
// visible scrolled up: accumulate as before
assert.deepStrictEqual(guard.decideUnseenArrival(
  Object.assign({}, base, { nearBottom: false })),
  { unseen: 5, scrollToLatest: false, reason: 'scrolled-up' });
// baseline switch/first paint clears + scrolls
// even hidden: history never counts as unseen
assert.deepStrictEqual(guard.decideUnseenArrival(
  Object.assign({}, base, { sameRoom: false, hidden: true })),
  { unseen: 0, scrollToLatest: true, reason: 'baseline' });
// own-send clears + scrolls even if the tab hid
// mid-flight: your own message never badges
assert.deepStrictEqual(guard.decideUnseenArrival(
  Object.assign({}, base, { ownSend: true, hidden: true })),
  { unseen: 0, scrollToLatest: true, reason: 'own-send' });
// unknown shapes change nothing
for (const state of [{}, null, undefined,
     { sameRoom: true, fresh: -1, unseen: 3 },
     { sameRoom: true, fresh: 1.5, unseen: 3 },
     { sameRoom: true, fresh: '2', unseen: 3 }]) {
  const got = guard.decideUnseenArrival(state);
  assert.strictEqual(got.reason, 'unknown');
  assert.strictEqual(got.scrollToLatest, false);
}
assert.strictEqual(guard.decideUnseenArrival(
  { sameRoom: true, fresh: -1, unseen: 3 }).unseen, 3,
  'unknown shape must not erase the carried count');
assert(!/[^\x00-\x7F]/.test(renderer),
  'unseen-visibility module must stay ASCII, no emoji');

// PAGE wiring mirrors the module: ownSend is
// captured with near before forceScroll resets,
// hidden blocks both the clear and the scroll,
// baseline/own-send exceptions stay explicit
assert(page.includes(
  'let near=forceScroll||' +
  'log.scrollHeight-log.scrollTop-log.clientHeight<80,' +
  'ownSend=forceScroll;'),
  'load() must capture ownSend before forceScroll resets');
assert(page.includes(
  'if(!sameRoom){unseenNew=0;near=true}' +
  'else if(ownSend||(near&&!document.hidden))unseenNew=0;' +
  'else unseenNew+=fresh;'),
  'hidden arrivals must accumulate, not clear as read');
assert(page.includes(
  'renderPill();' +
  'if(near&&(!document.hidden||ownSend||!sameRoom))' +
  'log.scrollTop=log.scrollHeight'),
  'hidden arrivals must not autoscroll unseen');
assert(page.includes(
  "document.addEventListener('visibilitychange'," +
  '()=>{if(!document.hidden){load();loadTasks();updateTitle()}});'),
  'becoming visible must refresh at once, not wait out the timer');

// prior wiring intact: ui-11 discard, ui-01 title
// badge over unseenNew, polling, no live region
assert(page.includes('if(reqRoom!=room||reqSeq!=loadSeq)return;'),
  'ui-11 load-settle discard must stay intact');
assert(page.includes(
  'function updateTitle(){let t=(unseenNew?'),
  'ui-01 title badge must keep reading unseenNew');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact: polling feeds the badge');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-unseen-visibility-ok');
