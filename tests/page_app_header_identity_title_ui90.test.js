'use strict';
/* PAGE app-header-identity-
   title wiring guard (ui-90):
   src/ui/components/app-
   header-identity-title-
   ui90.js wired into PAGE.
   ui-31 titled the Name input
   and ui-32 the owner-token
   input, but the identity
   wrapper holding both
   carried none, so hover in
   the gaps between label,
   name and token never
   spelled out the pair
   together. PAGE now puts
   the label only in the
   wrapper title; visible
   text, CSS and layout
   unchanged (owner #1566
   design gate). The token
   value is never passed or
   echoed, only a boolean.
   Static guard + pure units;
   CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/app-header-identity-title-ui90.js', 'utf8');
const ahi = require(
  '../src/ui/components/app-header-identity-title-ui90.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: name and token flag labelled together,
// blank named in words, malformed either side yields
// no title, token value itself never accepted
assert.strictEqual(ahi.appHeaderIdentityTitle('you', false),
  'Identity: posting as you, no owner token set');
assert.strictEqual(ahi.appHeaderIdentityTitle('ui-90', true),
  'Identity: posting as ui-90, owner token set');
assert.strictEqual(ahi.appHeaderIdentityTitle('  ui-90  ', false),
  'Identity: posting as ui-90, no owner token set');
assert.strictEqual(ahi.appHeaderIdentityTitle('', true),
  'Identity: no name set, owner token set');
assert.strictEqual(ahi.appHeaderIdentityTitle('   ', false),
  'Identity: no name set, no owner token set');
for (const bad of [1, null, undefined, {}, [], true]) {
  assert.strictEqual(ahi.appHeaderIdentityTitle(bad, false), '',
    'bad name must yield empty title: ' + String(bad));
}
for (const bad of ['secret', '', 1, 0, null, undefined, {}]) {
  assert.strictEqual(ahi.appHeaderIdentityTitle('you', bad), '',
    'bad token flag must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'app-header-identity-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// wrapper title, visible identity markup intact
assert(page.includes(
  "function ahiTitle(n,s){if(typeof n!='string'" +
  "||typeof s!='boolean')return '';let t=n.trim();" +
  "return 'Identity: '+(t?'posting as '+t:'no name set')" +
  "+', '+(s?'owner token set':'no owner token set')}"),
  'PAGE ahiTitle must mirror the module');
assert(page.includes(
  "<span class=tc-app-header__identity " +
  "title='Identity: posting as you, no owner token set'>"),
  'identity wrapper must carry initial ahiTitle title');
assert(page.includes(
  'identityEl.title=ahiTitle(agent.value,!!ownertoken.value)'),
  'refresh must pass name plus token-set boolean only');
assert(!page.includes('ahiTitle(agent.value,ownertoken.value)'),
  'token value itself must never reach the title');
assert(page.includes(
  "agent.addEventListener('input',ahiRefresh);" +
  "ownertoken.addEventListener('input',ahiRefresh);"),
  'identity title must refresh on name and token input');
assert(page.includes(
  '<label>Name <input id=agent class=tc-app-header__input ' +
  'value=you size=10 autocomplete=username></label>'),
  'visible Name input markup must stay intact');
assert(!page.includes('.tc-app-header-identity-title'),
  'new visible app-header-identity-title styling added');
console.log('page-app-header-identity-title-ui90-ok');
