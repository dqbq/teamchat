'use strict';
/* PAGE relative-time wiring guard (ui-20):
   src/ui/components/relative-time-ui20.js wired
   into PAGE. ui-18 gave each message its HH:MM
   clock and the divider its date, but neither
   says how old a message is: a screen reader
   hears a bare clock, a hover shows nothing.
   PAGE now puts the age label only in the
   <time> title and aria-label ("Sent HH:MM,
   N minutes ago"); visible text, CSS and
   layout are unchanged (owner #1566 design
   gate). Malformed or future stamps get no
   label, never a faked age. Static guard +
   pure units; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/relative-time-ui20.js', 'utf8');
const rt = require('../src/ui/components/relative-time-ui20.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: age buckets, singular/plural, floors
const now = Date.parse('2026-12-30T12:00:00Z');
function ago(sec) {
  return rt.relativeLabel(
    new Date(now - sec * 1000).toISOString(), now);
}
assert.strictEqual(ago(0), 'just now');
assert.strictEqual(ago(59), 'just now');
assert.strictEqual(ago(60), '1 minute ago');
assert.strictEqual(ago(119), '1 minute ago');
assert.strictEqual(ago(120), '2 minutes ago');
assert.strictEqual(ago(3599), '59 minutes ago');
assert.strictEqual(ago(3600), '1 hour ago');
assert.strictEqual(ago(86399), '23 hours ago');
assert.strictEqual(ago(86400), '1 day ago');
assert.strictEqual(ago(3 * 86400), '3 days ago');
// future, absent or malformed: no label, never faked
assert.strictEqual(ago(-1), '');
assert.strictEqual(ago(-86400), '');
for (const bad of ['', null, undefined, 0, 42, {}, 'not-a-time']) {
  assert.strictEqual(rt.relativeLabel(bad, now), '',
    'bad time must yield empty label: ' + String(bad));
}
assert.strictEqual(
  rt.relativeLabel('2026-12-30T11:00:00Z', NaN), '');
assert(!/[^\x00-\x7F]/.test(renderer),
  'relative-time module must stay ASCII, no emoji');

// PAGE wiring mirrors the module, label only in
// title + aria-label on the existing time element
assert(page.includes(
  "function relLabel(iso){let t=new Date(iso).getTime();" +
  "if(isNaN(t))return '';" +
  'let s=Math.floor((Date.now()-t)/1000);' +
  "if(s<0)return '';if(s<60)return 'just now';" +
  'let m=Math.floor(s/60);' +
  "if(m<60)return m+(m==1?' minute ago':' minutes ago');" +
  'let h=Math.floor(m/60);' +
  "if(h<24)return h+(h==1?' hour ago':' hours ago');" +
  'let d=Math.floor(h/24);' +
  "return d+(d==1?' day ago':' days ago')}"),
  'PAGE relLabel must mirror relativeLabel');
assert(page.includes("let rel=clock?relLabel(iso):'';"),
  'rel must derive from the same iso as the clock');
assert(page.includes(
  `(clock?'<time class="tc-msg__time" datetime="'+esc(iso)+'"'` +
  `+(rel?' title="'+esc(rel)+'" aria-label="Sent '+clock+', '` +
  `+esc(rel)+'"':'')+'>'+clock+'</time>':'')`),
  'time element must carry title/aria-label, clock text unchanged');
// visible look untouched: same class, no new CSS rule
assert(!page.includes('.tc-msg__rel'),
  'new visible relative-time styling added');
assert(page.includes(
  "'+mentionHtml(m.b)+'</p>'"), 'message body render lost');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-relative-time-ui20-ok');
