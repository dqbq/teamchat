'use strict';
/* PAGE mention-highlight wiring guard (ui-19):
   src/ui/components/mention-highlight-ui19.js
   wired into PAGE. ui-18 gave each message its
   clock, but the body hid who it addresses: an
   @brainGAS order got only a card edge and the
   mention was plain text in a long body. PAGE
   now wraps mention segments in a token-only
   span, escaping every segment through esc()
   first, so highlighting is never injection.
   A mention needs a word boundary, so emails
   and @@ stay plain. Token-only CSS: accent
   token, semibold, forced-colors covered; no
   raw colour, no new token. Static guard +
   pure units; CI judge, no local build. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8').replace(/\\"/g, '"');
const renderer =
  fs.readFileSync('src/ui/components/mention-highlight-ui19.js', 'utf8');
const mh = require('../src/ui/components/mention-highlight-ui19.js');

for (const marker of fs.readFileSync('tests/golden/page-markers.txt', 'utf8')
       .split('\n').filter(Boolean)) {
  assert(page.includes(marker), 'golden page marker lost: ' + marker);
}

// pure module: segments cover the input, mentions flagged
function mentions(text) {
  const segs = mh.segments(text);
  assert.strictEqual(segs.map(s => s.text).join(''), text,
    'segments must cover input: ' + text);
  return segs.filter(s => s.mention).map(s => s.text);
}
assert.deepStrictEqual(mentions('@brainGAS order dao'), ['@brainGAS']);
assert.deepStrictEqual(mentions('hi @ui-19 and @db_19!'),
  ['@ui-19', '@db_19']);
assert.deepStrictEqual(mentions('(@api-19) [@arch-21]'), ['@api-19', '@arch-21']);
assert.deepStrictEqual(mentions('mail a@b.com, @@x, x@y'), []);
assert.deepStrictEqual(mentions('@ui-19- done, @-bad, @ alone'), ['@ui-19']);
assert.deepStrictEqual(mentions('no mentions here'), []);
assert.deepStrictEqual(mh.segments(''), []);
for (const bad of [null, undefined, 0, 42, {}]) {
  assert.deepStrictEqual(mh.segments(bad), [],
    'non-string must yield no segments: ' + String(bad));
}
assert(!/[^\x00-\x7F]/.test(renderer),
  'mention-highlight module must stay ASCII, no emoji');

// PAGE wiring mirrors the module: same boundary
// regex, every segment escaped, mention wrapped
assert(page.includes(
  'function mentionHtml(s){let out=\'\',last=0,m;' +
  'let re=/(^|[^A-Za-z0-9_@])(@[A-Za-z0-9](?:[A-Za-z0-9_-]*[A-Za-z0-9])?)/g;' +
  'while((m=re.exec(s))){let at=m.index+m[1].length;' +
  'out+=esc(s.slice(last,at))+' +
  '\'<span class="tc-msg__mention" title="\'+esc(mmTitle(m[2]))+\'">\'+esc(m[2])+\'</span>\';' +
  'last=at+m[2].length}return out+esc(s.slice(last))}'),
  'PAGE mentionHtml must mirror segments() with esc() on every part');
assert(page.includes(
  '\'<p class="tc-msg__body" title="\'+esc(mbTitle(m.b))+\'">\'+mentionHtml(m.b)+\'</p>\''),
  'message body must render through mentionHtml');
assert(!page.includes("'+esc(m.b)+'</p>'"),
  'raw escaped body paragraph must be gone');
// quote and reply paths keep their own escaping
assert(page.includes('esc(msgMap[m.rid].b.slice(0,80))'),
  'quote body escaping lost');
assert(page.includes('onclick=setReply('), 'reply handler lost');

// token-only CSS: existing accent token, no raw colour
const rule = page.match(/\.tc-msg__mention\{([^}]*)\}/);
assert(rule, 'PAGE CSS missing .tc-msg__mention rule');
for (const decl of ['color:var(--tc-accent)', 'font-weight:600']) {
  assert(rule[1].includes(decl), 'tc-msg__mention missing ' + decl);
}
assert(!/#[0-9a-fA-F]{3,8}\b/.test(rule[1]),
  'tc-msg__mention must stay token-only, no raw hex');
assert(/forced-colors:active\)\{[^}]*\.tc-msg__mention/.test(page),
  'forced-colors must cover tc-msg__mention');
assert(!page.includes('aria-live='),
  'live region added to wholesale re-rendered PAGE');

console.log('page-mention-highlight-ui19-ok');
