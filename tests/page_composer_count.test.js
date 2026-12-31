'use strict';
/* PAGE composer count wiring guard (design-11):
   composer.css tc-composer-meta/-count (design-11 staged,
   renderer src/ui/components/composer.js) wired into PAGE,
   completing the contract page_composer.test.js left staged.
   The count is the exact url-encoded payload length PAGE
   will POST, because the server cap TC_SECURITY_MAX_BODY
   measures that whole encoded body (Content-Length), not
   message characters -- a char count or maxlength would
   lie, worst for Bangla percent-encoding, and send() used
   to clear the input even on a 413. Over the cap: words
   say so (never colour alone), Send disabled, Enter
   guarded via send(). Adaptations pinned: staged meta
   surface background dropped (PAGE card is the shell);
   renderer aria-live dropped for aria-describedby so
   typing does not announce every keystroke; the owner
   token value is never shown, only its encoded length
   inside the total. Static guard; CI judge, no local
   build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const staged = fs.readFileSync('src/design/composer.css', 'utf8');
const renderer = fs.readFileSync(
  'src/ui/components/composer.js', 'utf8');
const tokens = fs.readFileSync('src/design/tokens.css', 'utf8');
const security = fs.readFileSync('src/security/security.h', 'utf8');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// the PAGE cap is the server cap, read from its single source
const cap = security.match(/#define TC_SECURITY_MAX_BODY (\d+)/);
assert(cap, 'TC_SECURITY_MAX_BODY missing from security.h');
assert.strictEqual(cap[1], '8192', 'server body cap changed: ' +
  cap[1] + ' -- PAGE count must move with it');
assert(page.includes('over=n>' + cap[1]),
  'PAGE over-check does not use the server cap');
assert(page.includes("n+' / " + cap[1] + "'"),
  'PAGE count label does not show the server cap');

// staged contract + renderer still exist, PAGE wires them
for (const cls of ['tc-composer-meta', 'tc-composer-count']) {
  assert(staged.includes('.' + cls), 'staged css missing .' + cls);
  assert(renderer.includes(cls), 'renderer missing ' + cls);
  assert(page.includes('.' + cls + '{'), 'PAGE CSS missing .' + cls);
  assert(page.includes('class=' + cls), 'PAGE markup missing ' + cls);
}
assert(staged.includes('.tc-composer-count.is-over'),
  'staged is-over rule lost');
for (const sel of [
  '.tc-composer-meta{display:flex;justify-content:flex-end;' +
    'padding:var(--tc-space-1) var(--tc-space-3) 0;' +
    'font-family:var(--tc-font-sans)}',
  '.tc-composer-count{color:var(--tc-text-muted);' +
    'font-size:var(--tc-font-size-sm);' +
    'font-variant-numeric:tabular-nums}',
  '.tc-composer-count.is-over{color:var(--tc-order-accent);' +
    'font-weight:600}',
  '.tc-composer-count,.tc-composer-count.is-over{color:CanvasText}',
]) {
  assert(page.includes(sel), 'PAGE CSS missing ' + sel);
}
// every token the wired rules use is a real tokens.css token
// and defined in PAGE :root
const root = page.match(/:root\{([^}]*)\}/);
assert(root, 'PAGE :root token block missing');
for (const tok of ['--tc-space-1', '--tc-space-3', '--tc-font-sans',
                   '--tc-font-size-sm', '--tc-text-muted',
                   '--tc-order-accent']) {
  assert(tokens.includes(tok + ':'),
    'token not in tokens.css: ' + tok);
  assert(root[1].includes(tok + ':'),
    'token used but not defined in PAGE: ' + tok);
}

// live markup: count under the composer, input described by
// it, no maxlength truncation, no per-keystroke live region
assert(page.includes(
  "<div class=tc-composer-meta " +
  "title='Composer meta: 0 / 8192 characters'>" +
  "<span id=composercount class=tc-composer-count>0 / 8192</span>" +
  "</div>"), 'composer meta/count markup missing');
assert(page.includes("aria-describedby=composercount"),
  'message input not described by the count');
assert(!page.includes('maxlength='),
  'maxlength would silently truncate instead of counting');
assert(!page.includes('id=composercount class=tc-composer-count ' +
                     'aria-live'),
  'count must not announce every keystroke');

// honest unit: exact encoded payload, single source shared
// by the count and the actual POST body; never char count
assert(page.includes(
  'function payloadText(){return new URLSearchParams(' +
  '{room:room,agent:agent.value,body:body.value,' +
  'reply_to:replyTo,owner_token:ownertoken.value}).toString()}'),
  'payloadText must encode exactly the fields send() posts');
assert(page.includes('let n=payloadText().length;'),
  'count must measure the encoded payload');
assert(page.includes('body:payloadText()}'),
  'send() must post the same payload the count measured');
assert(!page.includes('body.value.length'),
  'character count would lie against the encoded-body cap');

// over state: words + is-over + Send disabled, and send()
// itself refuses (Enter path) before clearing anything
assert(page.includes(
  "composercount.textContent=n+' / 8192'+" +
  "(over?' - too long to send, shorten it':'')"),
  'over state must say so in words, not colour alone');
assert(page.includes(
  "composercount.classList.toggle('is-over',over)"),
  'is-over class not toggled from the over state');
assert(page.includes(
  "let btn=document.querySelector('.tc-composer-send');" +
  "let state=sending?'sending':over?'over':body.value?'ready':'empty';" +
  "document.querySelector('.tc-composer').dataset.state=state;" +
  "btn.disabled=state!='ready';"),
  'Send must be disabled unless presence is ready (ui-08/ui-16)');
assert(page.includes('if(!body.value||!updateCount())return;'),
  'send() must refuse while over, before clearing the input');
assert(page.includes('return !over}'),
  'updateCount must report whether sending is allowed');

// count stays current: typing, name, token, reply, room,
// and once at startup (empty body still has payload bytes)
for (const hook of [
  "body.addEventListener('input',updateCount)",
  "agent.addEventListener('input',updateCount)",
  "ownertoken.addEventListener('input',updateCount)",
  'loadTasks();updateCount()}',
  'updateCount();body.focus()}',
  "replybar.innerHTML='';updateCount()}",
  'ownertoken.addEventListener(\'input\',updateCount);updateCount();',
]) {
  assert(page.includes(hook), 'count update hook missing: ' + hook);
}

// prior wiring intact
assert(page.includes(
  "<button type=button class='send tc-composer-send' " +
  'onclick=send()>Send</button>'), 'send button wiring lost');
assert(page.includes(
  "body.addEventListener('keydown',e=>{if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()})"),
  'Enter-to-send behaviour changed');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-composer-count-ok');
