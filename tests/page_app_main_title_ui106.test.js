'use strict';
/* PAGE app-main-title
   wiring guard (ui-106):
   src/ui/components/app-
   main-title-ui106.js
   wired into PAGE. ui-104
   titled the header
   wrapper and the pieces
   inside main carry their
   own titles, but the main
   wrapper itself carried
   no title, so hover in
   the gaps between its
   three columns never
   spelled out the app main
   together. PAGE now puts
   the label only in the
   main title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/app-main-title-ui106.js', 'utf8');
const am = require(
  '../src/ui/components/app-main-title-ui106.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: main labelled with brand and
// sections, trimmed, malformed or blank either
// side yields no title
assert.strictEqual(
  am.appMainTitle(
    'teamchat', 'Rooms, messages, agents and tasks'),
  'App main: teamchat - Rooms, messages, agents and tasks');
assert.strictEqual(
  am.appMainTitle('  teamchat  ', '  Rooms  '),
  'App main: teamchat - Rooms');
for (const bad of [1, null, undefined, {}, [], true, '', '   ']) {
  assert.strictEqual(am.appMainTitle(bad, 'Rooms'), '',
    'bad brand must yield empty title: ' + String(bad));
  assert.strictEqual(am.appMainTitle('teamchat', bad), '',
    'bad sections must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'app-main-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// main title, visible room-list markup intact
assert(page.includes(
  "function amTitle(b,s){if(typeof b!='string'" +
  "||typeof s!='string')return '';let x=b.trim(),y=s.trim();" +
  "return x&&y?'App main: '+x+' - '+y:''}"),
  'PAGE amTitle must mirror the module');
assert(page.includes(
  "<main title='App main: teamchat - " +
  "Rooms, messages, agents and tasks'>" +
  "<section class='card tc-room-list'"),
  'main must carry initial amTitle title');
assert(page.includes(
  "mainEl.title=amTitle('teamchat'," +
  "'Rooms, messages, agents and tasks')"),
  'main title must be set through amTitle');
assert(page.includes(
  "<section class='card tc-room-list' tabindex=0 " +
  "aria-label='Rooms' title='Room list section: Rooms'>"),
  'visible room-list markup must stay intact');
assert(!page.includes('.tc-app-main-title'),
  'new visible app-main-title styling added');
console.log('page-app-main-title-ui106-ok');
