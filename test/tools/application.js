'use strict';

const assert = require('node:assert/strict');
const { owns, graphsForApp } = require('../../tools/shared/application.js');
const apps = ['nxvm', 'my5160', 'my5170', 'mydeskpro386', 'mypc110', 'myob300', 'mynes', 'myraidenii', 'runos'];
for (const app of apps) {
    const labels = ['unit', 'app-' + app];
    const name = app + '.unit';
    assert.deepEqual(apps.filter(a => owns(a, 'x64', name, labels)), [app]);
}
assert(owns('nxvm', 'x64', 'nxvm-whp.integration/window', ['integration', 'nxvm-whp']));
assert(!owns('nxvm', 'x64', 'integration.x86-nxvm-board-contract-whp', ['integration', 'x86-nxvm']));
assert(owns('my5170', 'x64', 'integration.session-ini-status-smoke', ['integration', 'x86-nxvm']));
assert(!owns('my5170', 'x86', 'integration.session-ini-status-smoke', ['integration', 'x86-nxvm']));
assert(owns('runos', 'x64', 'x86-core-whp.links/runos', ['unit', 'x86-core-whp']));
assert(!owns('myob300', 'x64', 'x86-core-soft.cpu/cpu_v30_emulation', ['unit', 'x86-core-soft']));
const row = { id: 'x64-default', arch: 'x64', tree: 'shared' };
const graphs = graphsForApp([row, row], 'mypc110');
assert.equal(graphs.size, 1);
assert.deepEqual(graphs.get(row.id).required, ['unit', 'integration']);
