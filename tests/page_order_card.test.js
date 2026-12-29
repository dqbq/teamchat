'use strict';
/* PAGE order-card wiring guard (ui-01): the PAGE in teamserver.c must
   render owner orders with the order-card component's class contract
   (src/ui/components/order-card.js), pinned above engineer tasks, with
   every user text escaped. /api/tasks carries no order id, so the PAGE
   must not fake a jump hook. Static guard only; CI is the judge. */
const assert = require('assert');
const fs = require('fs');
const page = fs.readFileSync('teamserver.c', 'utf8');
const comp = fs.readFileSync('src/ui/components/order-card.js', 'utf8');

// class contract parity: every tc-order-card class the component emits
// (except the id/jump hooks, which need an id the API does not send yet)
// is styled and used by the PAGE.
for (const cls of ['tc-order-card', 'tc-order-card__head', 'tc-order-card__label',
                   'tc-order-card__text', 'tc-order-card__meta',
                   'tc-order-card__agent', 'tc-order-card__room']) {
  assert(comp.includes(cls), 'component lost ' + cls);
  assert(page.includes(cls), 'PAGE missing ' + cls);
}

// owner orders are the brainGAS task lines, rendered before engineer tasks
assert(page.includes("p.a=='brainGAS'"), 'PAGE does not split owner orders');
assert(page.indexOf('tc-order-card') < page.indexOf('let th='), 'orders not pinned first');
assert(page.includes('Owner order'), 'PAGE missing Owner order label');
assert(page.includes('Order received'), 'PAGE missing status badge label');

// user text stays escaped in the card; no fake jump without an order id
assert(page.includes("esc(p.x)"), 'order text not escaped');
assert(page.includes("esc('Owner order: '+p.x)"), 'aria-label not escaped');
assert(!page.includes('data-jump-to'), 'PAGE fakes a jump hook without an order id');

// engineer tasks render the tc-task-row contract (design-09
// wiring superseded the old .item rendering); empty state unchanged
assert(page.includes('tc-task-row__agent'), 'engineer task rows dropped');
assert(page.includes('tc-task-row__task'), 'engineer task text dropped');
assert(page.includes('no tasks'), 'empty state dropped');

console.log('page-order-card-ok');
