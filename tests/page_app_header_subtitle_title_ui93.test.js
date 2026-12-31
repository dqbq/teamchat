'use strict';
/* PAGE app-header-subtitle-
   title wiring guard (ui-93):
   src/ui/components/app-
   header-subtitle-title-
   ui93.js wired into PAGE.
   ui-91 titled the brand h2
   and ui-90 the identity
   wrapper, but the subtitle
   span tc-app-header__sub
   itself carried no title,
   so hover on the subtitle
   never spelled out that it
   is the brand subtitle.
   PAGE now puts the label
   only in the span title;
   visible text, CSS and
   layout unchanged (owner
   #1566 design gate).
   Static guard + pure
   units; CI judge, no
   local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/app-header-subtitle-title-ui93.js', 'utf8');
const ahs = require(
  '../src/ui/components/app-header-subtitle-title-ui93.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: subtitle labelled with its brand,
// trimmed, malformed or blank either side yields
// no title
assert.strictEqual(
  ahs.appHeaderSubtitleTitle(
    'agent team contribution system', 'teamchat'),
  'agent team contribution system - teamchat subtitle');
assert.strictEqual(
  ahs.appHeaderSubtitleTitle('  sub  ', '  teamchat  '),
  'sub - teamchat subtitle');
for (const bad of [1, null, undefined, {}, [], true, '', '   ']) {
  assert.strictEqual(ahs.appHeaderSubtitleTitle(bad, 'teamchat'), '',
    'bad subtitle must yield empty title: ' + String(bad));
  assert.strictEqual(ahs.appHeaderSubtitleTitle('sub', bad), '',
    'bad brand must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'app-header-subtitle-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// span title, visible subtitle markup intact
assert(page.includes(
  "function ahsTitle(s,b){if(typeof s!='string'" +
  "||typeof b!='string')return '';let x=s.trim(),y=b.trim();" +
  "return x&&y?x+' - '+y+' subtitle':''}"),
  'PAGE ahsTitle must mirror the module');
assert(page.includes(
  "<span class='sub tc-app-header__sub' " +
  "title='agent team contribution system - teamchat subtitle'>" +
  'agent team contribution system</span>'),
  'subtitle span must carry initial ahsTitle title');
assert(page.includes(
  "subEl.title=ahsTitle('agent team contribution system'," +
  "'teamchat')"),
  'subtitle title must be set through ahsTitle');
assert(page.includes(
  '<h2 class=tc-app-header__title ' +
  "title='teamchat: agent team contribution system'>" +
  'teamchat</h2>'),
  'visible brand markup must stay intact');
assert(!page.includes('.tc-app-header-subtitle-title'),
  'new visible app-header-subtitle-title styling added');
console.log('page-app-header-subtitle-title-ui93-ok');
