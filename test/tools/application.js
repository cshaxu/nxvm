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

const { outward, affected } = require('../../tools/shared/layers.js');
for (const app of apps) {
    assert.deepEqual(outward([app]), [app]);
    assert.deepEqual(affected(['src/app-' + app + '/main.c']), [app]);
}
const soft = outward(['x86-core-soft']);
const whp = outward(['x86-core-whp']);
assert(!soft.includes('x86-core-whp') && !whp.includes('x86-core-soft'));
assert(soft.includes('myraidenii') && !whp.includes('myraidenii'));
assert(!soft.includes('lib') && !whp.includes('emulator'));
assert(!outward(['x86-nxvm']).includes('x86-core-base'));
assert.deepEqual(new Set(outward(['lib']).filter(a => apps.includes(a))), new Set(apps));
assert.deepEqual(affected(['src/app-mynes/a.c', 'tools/shared/entry.js']), []);
assert.deepEqual(new Set(affected(['test/app-myob300/integration/desktop_native.c'])),
    new Set(['myob300', 'mypc110']));
