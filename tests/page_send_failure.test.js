'use strict';
/* PAGE send-failure wiring guard (ui-03):
   src/ui/components/send-result.js wired into PAGE send().
   send() used to clear the composer after any HTTP
   response, so a 403/413/500 silently ate the message
   (design-11 named this limit), and a network failure
   threw with no words near the composer. Now only a 2xx
   clears the text; failures keep text + reply target and
   say so in words (role=alert, sender action only, never
   a poll re-render; textContent only, escaping intact).
   Static guard + pure-module units; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/send-result.js', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const sendResult = require('../src/ui/components/send-result.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: only 2xx clears, every failure keeps text
for (const status of [200, 201, 204, 299]) {
  assert.deepStrictEqual(sendResult.decideSendResult({ status }),
    { ok: true, keepText: false, message: '' },
    'status ' + status + ' must clear');
}
for (const status of [400, 403, 404, 413, 500, 503]) {
  const r = sendResult.decideSendResult({ status });
  assert.strictEqual(r.ok, false, status + ' must fail');
  assert.strictEqual(r.keepText, true, status + ' must keep text');
  assert.strictEqual(r.message,
    'Not sent (' + status + '). Your text is kept; try again.');
}
const net = sendResult.decideSendResult({ networkError: true });
assert.strictEqual(net.ok, false);
assert.strictEqual(net.keepText, true);
assert.strictEqual(net.message,
  'Not sent - connection failed. Your text is kept; try again.');
// unknown outcome never clears
for (const opts of [{}, { status: 0 }, { status: 'x' }, null]) {
  const r = sendResult.decideSendResult(opts);
  assert.strictEqual(r.ok, false, 'unknown outcome must fail');
  assert.strictEqual(r.keepText, true, 'unknown outcome keeps text');
}
// renderer: escaped alert line on failure, empty on success
assert.strictEqual(sendResult.renderSendError({ status: 200 }), '');
assert.strictEqual(sendResult.renderSendError({ status: 403 }),
  '<div class="tc-send-error" role="alert">' +
  'Not sent (403). Your text is kept; try again.</div>');
assert(renderer.includes('tc-send-error'),
  'renderer missing tc-send-error');
assert(!/[^\x00-\x7F]/.test(renderer),
  'send-result module must stay ASCII, no emoji');

// PAGE CSS: token-only error line, hidden while empty
for (const sel of [
  '.tc-send-error{margin-top:var(--tc-space-1);' +
    'padding:0 var(--tc-space-3);' +
    'color:var(--tc-order-accent);' +
    'font-family:var(--tc-font-sans);' +
    'font-size:var(--tc-font-size-sm);font-weight:600;' +
    'line-height:1.4}',
  '.tc-send-error:empty{display:none;margin-top:0}',
  '@media(forced-colors:active){.tc-send-error{color:CanvasText}}',
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-space-1', '--tc-space-3',
                   '--tc-order-accent', '--tc-font-sans',
                   '--tc-font-size-sm']) {
  assert(tokens.includes(tok + ':'),
    'token not in tokens.css: ' + tok);
  assert(root[1].includes(tok + ':'),
    'token used but not defined in PAGE: ' + tok);
}

// mount: under the composer meta, empty by default
assert(page.includes(
  '<div class=tc-composer-meta ' +
  "title='Composer meta: 0 / 8192 characters'>" +
  '<span id=composercount class=tc-composer-count>0 / 8192</span>' +
  '</div><div id=senderror class=tc-send-error role=alert></div>'),
  'send error mount missing under composer meta');

// send(): error cleared per attempt, network + HTTP
// failures return before anything is cleared, words via
// textContent only (escaping intact, no innerHTML)
assert(page.includes(
  'async function send(){if(sending)return;' +
  'if(!body.value||!updateCount())return;sending=1;' +
  'let sentRoom=room,sentBody=body.value,sentReply=replyTo;' +
  "updateCount();senderror.textContent='';let r;try{" +
  "r=await fetch('/api/post',"),
  'send() must clear the old error and guard the fetch');
assert(page.includes(
  "body:payloadText()})}catch(e){" +
  "senderror.textContent='Not sent - connection failed. " +
  "Your text is kept; try again.';sending=0;updateCount();" +
  'body.focus();return}'),
  'network failure must keep text and say so');
assert(page.includes(
  "if(!r.ok){senderror.textContent='Not sent ('+r.status+'). " +
  "Your text is kept; try again.';sending=0;updateCount();" +
  'body.focus();return}'),
  'HTTP failure must keep text and say so with the status');
assert(!page.includes('senderror.innerHTML'),
  'error words must go through textContent, never innerHTML');
const failAt = page.indexOf('if(!r.ok){');
const clearAt = page.indexOf("body.value='';");
assert(failAt > 0 && clearAt > failAt,
  'failure branch must return before the composer is cleared');

// success path + prior wiring intact
assert(page.includes(
  "if(room==sentRoom&&body.value==sentBody)body.value='';" +
  'if(room==sentRoom&&replyTo==sentReply)clearReply();' +
  'else updateCount();if(room==sentRoom){forceScroll=1;body.focus()}' +
  'load();loadTasks();loadRooms()}'),
  'success must settle sent text only, autoscroll, reload (ui-10)');
assert(page.includes('body:payloadText()}'),
  'send() must post the payload the count measured');
assert(page.includes(
  "body.addEventListener('keydown',e=>{if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()})"),
  'Enter-to-send behaviour changed');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-send-failure-ok');
