'use strict';
const assert = require('assert');
const fs = require('fs');
const { renderRoomRow, unreadLabel } = require('../src/ui/components/room-row.js');

// unread cap
assert.strictEqual(unreadLabel(0), '');
assert.strictEqual(unreadLabel(-3), '');
assert.strictEqual(unreadLabel(7), '7');
assert.strictEqual(unreadLabel(150), '99+');

// empty name renders nothing
assert.strictEqual(renderRoomRow({}), '');
assert.strictEqual(renderRoomRow({ name: '' }), '');

// basic + active is not colour alone
let h = renderRoomRow({ name: 'agi-lab', topic: 'theorem-first', active: true, unread: 3 });
assert(h.includes('data-room="agi-lab"'));
assert(h.includes('aria-current="true"'));
assert(h.includes('tc-room-row--active'));
assert(h.includes('>3</span>'));
assert(h.includes('3 unread'));

// inactive: no aria-current, no pill when read
h = renderRoomRow({ name: 'upgrade-lab', unread: 0 });
assert(!h.includes('aria-current'));
assert(!h.includes('tc-room-row__unread'));

// attention only with unread
h = renderRoomRow({ name: 'upgrade-lab', unread: 120, attention: true });
assert(h.includes('tc-room-row--attention'));
assert(h.includes('99+'));
assert(h.includes('owner attention'));
h = renderRoomRow({ name: 'upgrade-lab', unread: 0, attention: true });
assert(!h.includes('tc-room-row--attention'));

// escaping: name/topic cannot break out (security-01 line)
h = renderRoomRow({ name: 'x"><script>1</script>', topic: "<b>'y'</b>", unread: 1 });
assert(!h.includes('<script>'));
assert(!h.includes('<b>'));
assert(h.includes('&quot;'));
assert(h.includes('&#39;'));

// no inline style / raw colour in renderer or css
const js = fs.readFileSync('src/ui/components/room-row.js', 'utf8');
const css = fs.readFileSync('src/design/room-row.css', 'utf8');
assert(!/style=/.test(js), 'inline style in renderer');
assert(!/#[0-9a-fA-F]{3,8}\b/.test(css), 'raw hex in room-row.css');
assert(css.includes('var(--tc-unread-fg)'), 'unread token consumed');
assert(css.includes('min-height: 48px'), '48px tap row');

console.log('room-row-ok');
