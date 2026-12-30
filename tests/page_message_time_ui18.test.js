'use strict';
/* PAGE message-time wiring guard (ui-18):
   src/ui/components/message-time-ui18.js wired
   into PAGE. load() already fetched
   /api/message-times for the day divider, but
   no message showed its own time, so a long
   room gave no sense of when an order landed.
   The meta head now ends with a real
   <time class=tc-msg__time datetime=iso>HH:MM
   </time> in the viewer's local timezone, the
   same local-day basis the divider groups by.
   Missing or malformed time renders nothing --
   never a faked clock. Token-only CSS: muted
   text token, small font token, tabular
   numerals, pushed to the head's end; no raw
   colour, no new token. Static guard + pure
   units; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/message-time-ui18.js', 'utf8');
const mt = require('../src/ui/components/message-time-ui18.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: valid ISO -> zero-padded local HH:MM
function localHHMM(iso) {
  const d = new Date(iso);
  return String(d.getHours()).padStart(2, '0') + ':' +
    String(d.getMinutes()).padStart(2, '0');
}
for (const iso of ['2026-12-30T05:10:03Z', '2026-01-01T00:05:00Z',
                   '2026-06-15T23:59:59Z']) {
  assert.strictEqual(mt.clockLabel(iso), localHHMM(iso), iso);
  assert(/^\d{2}:\d{2}$/.test(mt.clockLabel(iso)),
    'clock label must be HH:MM: ' + iso);
}
// absent or malformed time yields no label, never faked
for (const bad of ['', null, undefined, 0, 42, {}, 'not-a-time',
                   '2026-13-40T99:99:99Z']) {
  assert.strictEqual(mt.clockLabel(bad), '',
    'bad time must yield empty label: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'message-time module must stay ASCII, no emoji');

// PAGE wiring mirrors the module over the real
// times map load() already builds, and only a
// parseable time earns a <time> element
assert(page.includes(
  "let iso=m.id?times[m.id]:'';" +
  'let tm=iso?new Date(iso):null;' +
  "let clock=tm&&!isNaN(tm)?" +
  "String(tm.getHours()).padStart(2,'0')+':'+" +
  "String(tm.getMinutes()).padStart(2,'0'):'';"),
  'PAGE clock must mirror clockLabel over times[m.id]');
assert(page.includes(
  `(clock?'<time class="tc-msg__time" datetime="'+esc(iso)+'"'` +
  `+(rel?' title="'+esc(rel)+'" aria-label="Sent '+clock+', '` +
  `+esc(rel)+'"':'')+'>'+clock+'</time>':'')`),
  'meta head must end with a real time element or nothing');
// agent/id head contract and reply path untouched
assert(page.includes('<header class="tc-msg__head" title="' + `'+esc(mhTitle(m.a,m.id))+'">` +
  `<span class="a tc-msg__agent" title="'+` +
  `esc(maTitle(m.a,m.id))+'">`),
  'agent head span lost');
assert(page.includes(`'<span class="tc-msg__id" title="'+` +
  `esc(miTitle(m.id))+'">#'+m.id+'</span>'`),
  'titled message id span lost (ui-45)');
assert(page.includes('onclick=setReply('+ "'+m.id+'" +')>reply</button>') ||
       page.includes('onclick=setReply('),
  'reply handler lost');
// day divider still groups by the same times data
assert(page.includes("txt('/api/message-times?room='"),
  'message-times fetch lost');

// token-only CSS: existing tokens, no raw colour
const rule = page.match(/\.tc-msg__time\{([^}]*)\}/);
assert(rule, 'PAGE CSS missing .tc-msg__time rule');
for (const decl of ['margin-left:auto',
                    'color:var(--tc-text-muted)',
                    'font-size:var(--tc-font-size-sm)',
                    'font-variant-numeric:tabular-nums',
                    'white-space:nowrap']) {
  assert(rule[1].includes(decl), 'tc-msg__time missing ' + decl);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(rule[1]),
  'tc-msg__time must stay token-only, no raw hex');
assert(page.includes('.tc-msg__time{color:CanvasText}') ||
       /forced-colors:active\)\{\.tc-msg__head,[^}]*\.tc-msg__time/.test(page),
  'forced-colors must cover tc-msg__time');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-message-time-ui18-ok');
