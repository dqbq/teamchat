'use strict';
/* PAGE app-header-brand-
   title wiring guard (ui-91):
   src/ui/components/app-
   header-brand-title-ui91.js
   wired into PAGE. ui-90
   titled the identity
   wrapper and ui-31/ui-32
   its inputs, but the brand
   h2 tc-app-header__title
   and its subtitle span
   carried no title at all,
   so hover on the brand
   never spelled brand and
   subtitle together. PAGE
   now puts the label only
   in the h2 title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). Static
   guard + pure units; CI
   judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/app-header-brand-title-ui91.js', 'utf8');
const ahb = require(
  '../src/ui/components/app-header-brand-title-ui91.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: brand and subtitle labelled together,
// trimmed, malformed or blank either side yields
// no title
assert.strictEqual(
  ahb.appHeaderBrandTitle('teamchat',
    'agent team contribution system'),
  'teamchat: agent team contribution system');
assert.strictEqual(ahb.appHeaderBrandTitle('  teamchat  ', '  sub  '),
  'teamchat: sub');
for (const bad of [1, null, undefined, {}, [], true, '', '   ']) {
  assert.strictEqual(ahb.appHeaderBrandTitle(bad, 'sub'), '',
    'bad brand must yield empty title: ' + String(bad));
  assert.strictEqual(ahb.appHeaderBrandTitle('teamchat', bad), '',
    'bad subtitle must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'app-header-brand-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// h2 title, visible brand markup intact
assert(page.includes(
  "function ahbTitle(b,s){if(typeof b!='string'" +
  "||typeof s!='string')return '';let x=b.trim(),y=s.trim();" +
  "return x&&y?x+': '+y:''}"),
  'PAGE ahbTitle must mirror the module');
assert(page.includes(
  '<h2 class=tc-app-header__title ' +
  "title='teamchat: agent team contribution system'>" +
  'teamchat</h2>'),
  'brand h2 must carry initial ahbTitle title');
assert(page.includes(
  "brandEl.title=ahbTitle('teamchat'," +
  "'agent team contribution system')"),
  'brand title must be set through ahbTitle');
assert(page.includes(
  "<span class='sub tc-app-header__sub' " +
  "title='agent team contribution system - teamchat subtitle'>" +
  'agent team contribution system</span>'),
  'visible subtitle markup must stay intact');
assert(!page.includes('.tc-app-header-brand-title'),
  'new visible app-header-brand-title styling added');
console.log('page-app-header-brand-title-ui91-ok');
