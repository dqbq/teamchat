'use strict';
/* PAGE panel-refresh wiring guard (ui-06):
   src/ui/components/panel-refresh.js wired into PAGE
   loadRooms/loadAgents/loadTasks. ui-05 kept the log
   DOM on an unchanged poll, but the side panels
   still reassigned innerHTML wholesale -- tasks
   every 3s, rooms/agents every 15s -- wiping a
   selection being copied from an order/task and
   dropping keyboard focus from a room button.
   Now unchanged rendered HTML keeps the live panel
   DOM; changed HTML renders exactly as before.
   No placeholder override: caches start null, so
   the initial loading markup is always replaced.
   Polling, markup, escaping and aria untouched.
   Static guard + pure-module units; CI judge,
   no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/panel-refresh.js', 'utf8');
const panelRefresh = require('../src/ui/components/panel-refresh.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: identical HTML keeps the live panel DOM
assert.strictEqual(panelRefresh.decidePanelRefresh(
  { previousHtml: '<div>a</div>', nextHtml: '<div>a</div>' }), 'keep');
assert.strictEqual(panelRefresh.decidePanelRefresh(
  { previousHtml: '', nextHtml: '' }), 'keep');
// any change renders: new task, active room, empty state
assert.strictEqual(panelRefresh.decidePanelRefresh(
  { previousHtml: '<div>a</div>', nextHtml: '<div>a</div><div>b</div>' }),
  'render');
assert.strictEqual(panelRefresh.decidePanelRefresh(
  { previousHtml: '<div>a</div>', nextHtml: '' }), 'render');
// nothing rendered yet always renders: loading markup replaced
for (const previousHtml of [null, undefined, 0, {}]) {
  assert.strictEqual(panelRefresh.decidePanelRefresh(
    { previousHtml, nextHtml: '<div>a</div>' }), 'render',
    'first panel render must not be skipped');
}
// a bad next render never blanks the current panel
for (const nextHtml of [null, undefined, 0, {}]) {
  assert.strictEqual(panelRefresh.decidePanelRefresh(
    { previousHtml: '<div>a</div>', nextHtml }), 'keep',
    'non-string nextHtml must keep the panel');
}
assert.strictEqual(panelRefresh.decidePanelRefresh(null), 'keep');
assert.strictEqual(panelRefresh.decidePanelRefresh(), 'keep');
assert(!/[^\x00-\x7F]/.test(renderer),
  'panel-refresh module must stay ASCII, no emoji');

// PAGE wiring mirrors the module decision over real state
assert(page.includes(
  'let lastRoomsHtml=null,lastAgentsHtml=null,lastTasksHtml=null;'),
  'PAGE must cache the last rendered panel HTML');
assert(page.includes('let nextRoomsHtml=ls.length?'),
  'loadRooms must render to a candidate, not straight to DOM');
assert(page.includes('let nextAgentsHtml=ls.length?'),
  'loadAgents must render to a candidate, not straight to DOM');
assert(page.includes('let nextTasksHtml=(sec('),
  'loadTasks must render to a candidate, not straight to DOM');
assert(!page.includes('rooms.innerHTML=ls.length?'),
  'loadRooms must not wholesale-reassign rooms.innerHTML');
assert(!page.includes('agents.innerHTML=ls.length?'),
  'loadAgents must not wholesale-reassign agents.innerHTML');
assert(!page.includes('tasks.innerHTML=(sec('),
  'loadTasks must not wholesale-reassign tasks.innerHTML');
assert(page.includes(
  'if(nextRoomsHtml!=lastRoomsHtml)' +
  '{lastRoomsHtml=nextRoomsHtml;rooms.innerHTML=nextRoomsHtml}'),
  'rooms panel must render only on change');
assert(page.includes(
  'if(nextAgentsHtml!=lastAgentsHtml)' +
  '{lastAgentsHtml=nextAgentsHtml;agents.innerHTML=nextAgentsHtml}'),
  'agents panel must render only on change');
assert(page.includes(
  'if(nextTasksHtml!=lastTasksHtml)' +
  '{lastTasksHtml=nextTasksHtml;tasks.innerHTML=nextTasksHtml}'),
  'tasks panel must render only on change');

// prior wiring intact: endpoints, count, polling, log keep
assert(page.includes("txt('/api/rooms')"), 'rooms endpoint changed');
assert(page.includes("txt('/api/agents')"), 'agents endpoint changed');
assert(page.includes("txt('/api/tasks?room='"), 'tasks endpoint changed');
assert(page.includes('roomcount.textContent=ls.length'),
  'room count update must stay intact');
assert(page.includes('setInterval(()=>{load();loadTasks()},3000)'),
  '3s poll must stay intact');
assert(page.includes('setInterval(()=>{loadRooms();loadAgents()},15000)'),
  '15s poll must stay intact');
assert(page.includes('let lastLogHtml=null;'),
  'ui-05 log-refresh cache must stay intact');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-panel-refresh-ok');
