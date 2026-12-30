'use strict';
/* PAGE title-badge wiring guard (ui-01):
   src/ui/components/title-badge.js wired into PAGE.
   The ui-02 pill counts unseen arrivals below the
   fold, but only inside the page; tabs for different
   rooms/hosts were identical and silent. document.title
   now shows the room, plus the pill's unseen count
   (same 99+ cap) only while unseen messages wait.
   Adaptations pinned: PAGE refreshes the title on a
   1s timer plus once at startup instead of inside
   renderPill(), whose unchanged-count early return
   protects pill keyboard focus across polls and stays
   byte-identical; unseen only changes on the 3s load
   poll, so the lag is invisible. The title is set
   only when it changed, never announced (no live
   region), and the room is the real current room --
   no count is invented beyond unseenNew. Static
   guard + pure-module units; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/title-badge.js', 'utf8');
const titleBadge = require('../src/ui/components/title-badge.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: badge only while unseen wait, 99+ cap
assert.strictEqual(
  titleBadge.formatTitle({ room: 'upgrade-lab', unseen: 0 }),
  'upgrade-lab - teamchat');
assert.strictEqual(
  titleBadge.formatTitle({ room: 'upgrade-lab', unseen: 1 }),
  '(1) upgrade-lab - teamchat');
assert.strictEqual(
  titleBadge.formatTitle({ room: 'agi-lab', unseen: 3 }),
  '(3) agi-lab - teamchat');
assert.strictEqual(
  titleBadge.formatTitle({ room: 'agi-lab', unseen: 99 }),
  '(99) agi-lab - teamchat');
assert.strictEqual(
  titleBadge.formatTitle({ room: 'agi-lab', unseen: 100 }),
  '(99+) agi-lab - teamchat');
assert.strictEqual(
  titleBadge.formatTitle({ room: 'agi-lab', unseen: 2.9 }),
  '(2) agi-lab - teamchat');
// invalid unseen is no badge, never NaN/negative in tab
for (const unseen of [-1, 'x', null, undefined, NaN, Infinity]) {
  assert.strictEqual(
    titleBadge.formatTitle({ room: 'agi-lab', unseen }),
    'agi-lab - teamchat', 'unseen ' + unseen + ' must not badge');
}
// no room still names the app, badge still works
assert.strictEqual(titleBadge.formatTitle({}), 'teamchat');
assert.strictEqual(titleBadge.formatTitle(null), 'teamchat');
assert.strictEqual(
  titleBadge.formatTitle({ room: '  ', unseen: 2 }), '(2) teamchat');
// room is plain text: controls stripped, length capped
assert.strictEqual(
  titleBadge.formatTitle({ room: ' a\nb\tc ', unseen: 0 }),
  'a b c - teamchat');
assert.strictEqual(titleBadge.cleanRoom('x'.repeat(60)).length, 40);
assert(!/[^\x00-\x7F]/.test(renderer),
  'title-badge module must stay ASCII, no emoji');

// PAGE wiring: same format, real room + unseenNew only
assert(page.includes(
  'function updateTitle(){let t=(unseenNew?' +
  "'('+(unseenNew>99?'99+':unseenNew)+') ':'')+" +
  "room+' - teamchat';if(document.title!=t)document.title=t}"),
  'updateTitle must mirror formatTitle over room/unseenNew');
// startup + 1s refresh; composer-count hooks untouched
assert(page.includes(
  "ownertoken.addEventListener('input',updateCount);" +
  'updateCount();updateTitle();' +
  'setInterval(updateTitle,1000);'),
  'title must set at startup and refresh on a 1s timer');
// pill focus guard untouched: early return byte-identical
assert(page.includes(
  'function renderPill(){if(pillShown==unseenNew)return;' +
  'pillShown=unseenNew;'),
  'renderPill early return must stay intact');
// room switch still clears unseen before load, so the
// next title refresh drops the old room badge
// ui-07 composer-draft seam: draft save/restore + reply
// clear now precede the title/unseen reset in pick().
assert(page.includes(
  'function pick(n){if(n!=room){') &&
  page.includes('unseenNew=0}title.textContent=n;' +
  'title.title=rhTitle(n);renderPill();load();'),
  'pick must still clear unseen on room switch');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-title-badge-ok');
