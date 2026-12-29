'use strict';
const assert = require('assert');
const { renderTaskRow } = require('../src/ui/components/task-row.js');
assert.strictEqual(renderTaskRow({}), '');
assert.strictEqual(renderTaskRow({ agent: 'design-08' }), '');
const html = renderTaskRow({ agent: '<design-08>', status: 'assigned', task: 'tasks <orders> UX' });
assert(html.includes('tc-task-row'), html);
assert(html.includes('&lt;design-08&gt;'), html);
assert(!html.includes('<design-08>'), html);
assert(html.includes('tasks &lt;orders&gt; UX'), html);
assert(html.includes('aria-label="Task for &lt;design-08&gt;, status assigned: tasks &lt;orders&gt; UX"'), html);
assert(!html.includes('style='), html);
assert(!html.includes('tc-badge'), html); // engineer tasks: no badge
assert(renderTaskRow({ agent: 'ui-01', task: 'order-card' }).includes('order-card'));
console.log('task-row-ok');
