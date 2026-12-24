'use strict';

const assert = require('node:assert/strict');
const { owns, graphsForApp } = require('../../tools/shared/application.js');
const apps = ['nxvm', 'my5160', 'my5170', 'mypc110', 'myob300', 'mynes', 'myraidenii', 'runos'];
for (const app of apps) {
    const labels = ['unit', 'app-' + app];
    const name = app + '.unit';
    assert.deepEqual(apps.filter(a => owns(a, 'x64', name, labels)), [app]);
}
assert(owns('nxvm', 'x64', 'nxvm-whp.integration/window', ['integration', 'nxvm-whp']));
assert(!owns('nxvm', 'x64', 'integration.nxvm-machine-board-contract-whp', ['integration', 'nxvm-machine']));
assert(owns('my5170', 'x64', 'integration.session-ini-status-smoke', ['integration', 'nxvm-product']));
assert(!owns('my5170', 'x86', 'integration.session-ini-status-smoke', ['integration', 'nxvm-product']));
assert(owns('runos', 'x64', 'x86-core-whp.links/app-runos', ['unit', 'x86-core-whp']));
assert(!owns('myob300', 'x64', 'x86-core-soft.cpu/cpu_v30_emulation', ['unit', 'x86-core-soft']));
const row = { id: 'x64-default', arch: 'x64', tree: 'shared' };
const graphs = graphsForApp([row, row], 'mypc110');
assert.equal(graphs.size, 1);
assert.deepEqual(graphs.get(row.id).required, ['unit', 'integration']);

const { outward, affected } = require('../../tools/shared/layers.js');
const manifest = 'src/nxvm-hardware/MANIFEST.sha256';
for (const [source, consumers] of [
    ['chips/hdc/ata_dma.c', ['runos']],
    ['board-base/xt_binding.c', ['my5160']],
    ['board-xt/xt_ppi_keyboard.c', ['my5160']],
    ['chips/xtkeyboard/keyboard.c', ['my5160']],
    ['chips/ppi8255/ppi.c', ['my5160']],
    ['chips/hdc/xebec.c', ['my5160']],
    ['board-base/xebec.c', ['my5160']],
    ['chips/hdc/wd1003.c', ['my5170']],
    ['chips/video/cga.c', ['my5160', 'my5170', 'nxvm']]
]) {
    const file = 'src/nxvm-hardware/' + source;
    assert.deepEqual(affected([file, manifest]), ['nxvm-hardware', ...consumers]);
    assert(affected([file, manifest, 'src/nxvm-hardware/board-base/hdc.c']).includes('runos'));
}
assert(affected([manifest]).includes('runos'));

for (const app of apps) {
    assert.deepEqual(outward([app]), [app]);
    assert.deepEqual(affected(['src/app-' + app + '/main.c']), [app]);
}
const soft = outward(['x86-core-soft']);
const whp = outward(['x86-core-whp']);
assert(!soft.includes('x86-core-whp') && !whp.includes('x86-core-soft'));
assert(soft.includes('myraidenii') && !whp.includes('myraidenii'));
assert(!soft.includes('lib') && !whp.includes('emulator'));
assert(!outward(['nxvm-hardware']).includes('x86-core-base'));
for (const layer of ['nxvm-machine', 'nxvm-product']) {
    assert.deepEqual(new Set(outward([layer]).filter(a => apps.includes(a))), new Set(apps.slice(0, 5)));
}
assert(outward(['nxvm-hardware']).includes('runos'));
assert.deepEqual(new Set(outward(['lib']).filter(a => apps.includes(a))), new Set(apps));
assert.deepEqual(affected(['src/app-mynes/a.c', 'tools/shared/entry.js']), []);
assert.deepEqual(new Set(affected(['test/app-myob300/integration/desktop_native.c'])),
    new Set(['myob300', 'mypc110']));

const { receivers, ownerTrees } = require('../../tools/shared/qualification.js');
assert.deepEqual(receivers(row.id, 'mypc110'), ['mypc110']);
assert.deepEqual(receivers('x64-common', undefined, 'lib'), ['lib']);
assert.deepEqual(receivers('x64-xt', undefined, undefined, [], []), ['my5160']);
assert(!receivers('x86-default', undefined, undefined, [], []).includes('x86-core-whp'));
const canonical = ['default', 'xt', 'at', 'runos'].flatMap(key =>
    receivers('x64-' + key, undefined, undefined, [], []));
assert.deepEqual(new Set(canonical), new Set([...apps, 'repository', 'lib', 'kvm', 'emulator',
    'x86-debug', 'ibmpc-product', 'app-utils', 'x86-core-base', 'x86-core-soft', 'x86-core-whp', 'nxvm-hardware', 'nxvm-machine', 'nxvm-product']));
assert.equal(new Set(canonical).size, canonical.length);
const native = receivers(row.id, undefined, undefined, whp, [{ ...row, app: 'nxvm', whp: true }]);
assert(native.includes('nxvm-machine') && native.includes('x86-core-whp'));
assert(!native.includes('myraidenii') && !native.includes('lib'));

const fs = require('node:fs');
const path = require('node:path');
const tree = require('../../tools/shared/workspace.js').fixture('registration');
try {
    fs.writeFileSync(path.join(tree, 'registrations.txt'),
        'lib|test/lib|80\nx86-core-soft|test/x86-core-soft|194\nx86-core-soft|owners/x86-core-soft|1\n');
    const [[id, link]] = ownerTrees(row.id, { tree }, ['x86-core-soft'], whp);
    assert.equal(id, 'x64-default.x86-core-soft');
    assert.equal(link.count, 1);
    assert.equal(link.files.length, 1);
    assert(link.files[0].endsWith('/owners/x86-core-soft'));
    const [[, full]] = ownerTrees(row.id, { tree }, ['x86-core-soft']);
    assert.equal(full.count, 195);
    assert.equal(full.files.length, 2);
    assert.throws(() => ownerTrees(row.id, { tree }, ['missing']), /Missing registration/);
} finally {
    fs.rmSync(tree, { recursive: true });
}
