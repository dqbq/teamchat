'use strict';
/* PAGE send-button-title wiring
   guard (ui-34): src/ui/
   components/send-button-
   title-ui34.js wired into PAGE.
   ui-31/ui-32/ui-33 titled the
   Name, owner-token and message
   inputs, but the Send button
   itself showed nothing on
   hover, so a disabled Send gave
   no reason in words. PAGE now
   puts the readiness label only
   in the button title, refreshed
   on input; the visible button,
   CSS and layout are unchanged
   (owner #1566 design gate). The
   draft and token are never
   echoed. Static guard + pure
   units; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer = fs.readFileSync(
  'src/ui/components/send-button-title-ui34.js', 'utf8');
const sb = require(
  '../src/ui/components/send-button-title-ui34.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: readiness exact, unknown state no title
assert.strictEqual(sb.sendButtonTitle('ready'),
  'Send message');
assert.strictEqual(sb.sendButtonTitle('empty'),
  'Write a message to send');
assert.strictEqual(sb.sendButtonTitle('over'),
  'Message too long to send');
for (const bad of ['sending', '', 1, null, undefined, NaN, {}, []]) {
  assert.strictEqual(sb.sendButtonTitle(bad), '',
    'bad state must yield empty title: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'send-button-title module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in the
// button title, visible button unchanged
assert(page.includes(
  "function sbTitle(s){return s=='ready'?'Send message':" +
  "s=='over'?'Message too long to send':" +
  "s=='empty'?'Write a message to send':''}"),
  'PAGE sbTitle must mirror the module');
assert(page.includes(
  "let sendbtn=document.querySelector('.tc-composer-send');" +
  'function sbRefresh(){sendbtn.title=sbTitle(' +
  "payloadText().length>8192?'over':body.value?'ready':'empty')}" +
  'sbRefresh();' +
  "body.addEventListener('input',sbRefresh);" +
  "agent.addEventListener('input',sbRefresh);" +
  "ownertoken.addEventListener('input',sbRefresh);"),
  'send-button title must set at startup and refresh on input');
// updateCount presence contract untouched (ui-08/ui-16)
assert(page.includes(
  "btn.disabled=state!='ready';" +
  "if(sending)btn.setAttribute('aria-busy','true');"),
  'updateCount disabled/aria-busy contract must stay intact');
// visible look untouched: no new CSS rule, no live region
assert(!page.includes('.tc-send-button-title'),
  'new visible send-button-title styling added');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-send-button-title-ui34-ok');
