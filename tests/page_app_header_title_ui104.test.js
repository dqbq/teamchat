'use strict';
/* PAGE app-header-title
   wiring guard (ui-104):
   src/ui/components/app-
   header-title-ui104.js
   wired into PAGE. ui-91
   titled the brand h2,
   ui-93 the subtitle span
   and ui-90 the identity
   wrapper, but the header
   wrapper itself carried
   no title, so hover in
   the gaps between those
   pieces never spelled
   out the app header
   together. PAGE now puts
   the label only in the
   header title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/app-header-title-ui104.js', 'utf8');
const ah = require(
  '../src/ui/components/app-header-title-ui104.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: header labelled with brand and
// subtitle, trimmed, malformed or blank either
// side yields no title
assert.strictEqual(
  ah.appHeaderTitle(
    'teamchat', 'agent team contribution system'),
  'App header: teamchat - agent team contribution system');
assert.strictEqual(
  ah.appHeaderTitle('  teamchat  ', '  sub  '),
  'App header: teamchat - sub');
for (const bad of [1, null, undefined, {}, [], true, '', '   ']) {
  assert.strictEqual(ah.appHeaderTitle(bad, 'sub'), '',
    'bad brand must yield empty title: ' + String(bad));
  assert.strictEqual(ah.appHeaderTitle('teamchat', bad), '',
    'bad subtitle must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'app-header-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// header title, visible brand markup intact
assert(page.includes(
  "function ahTitle(b,s){if(typeof b!='string'" +
  "||typeof s!='string')return '';let x=b.trim(),y=s.trim();" +
  "return x&&y?'App header: '+x+' - '+y:''}"),
  'PAGE ahTitle must mirror the module');
assert(page.includes(
  'Skip to message input</a>' +
  "<header title='App header: teamchat - " +
  "agent team contribution system'>"),
  'header must carry initial ahTitle title');
assert(page.includes(
  "headerEl.title=ahTitle('teamchat'," +
  "'agent team contribution system')"),
  'header title must be set through ahTitle');
assert(page.includes(
  '<h2 class=tc-app-header__title ' +
  "title='teamchat: agent team contribution system'>" +
  'teamchat</h2>'),
  'visible brand markup must stay intact');
assert(!page.includes('.tc-app-header-title'),
  'new visible app-header-title styling added');
console.log('page-app-header-title-ui104-ok');
