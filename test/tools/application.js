'use strict';

const assert = require('node:assert/strict');
const { owns, graphsForApp } = require('../../tools/shared/application.js');
const apps = ['nxvm', 'my5160', 'my5170', 'mypc110', 'myob300', 'mynes', 'myraidenii', 'runos'];
for (const app of apps) {
    const labels = ['unit', 'app-' + (app === 'nxvm' ? 'default' : app.replace(/^my/, ''))];
    const name = app + '.unit';
    assert.deepEqual(apps.filter(a => owns(a, 'x64', name, labels)), [app]);
}
assert(owns('nxvm', 'x64', 'nxvm-whp.integration/window', ['integration', 'nxvm-whp']));
assert(!owns('nxvm', 'x64', 'ibmpc-machine.integration/backend_contract_whp', ['integration', 'ibmpc-machine']));
assert(owns('my5170', 'x64', 'integration.session-ini-status-smoke', ['integration', 'ibmpc-machine']));
assert(!owns('my5170', 'x86', 'integration.session-ini-status-smoke', ['integration', 'ibmpc-machine']));
assert(owns('runos', 'x64', 'x86-core-whp.links/app-runos', ['unit', 'x86-core-whp']));
assert(!owns('myob300', 'x64', 'x86-core-soft.cpu/cpu_v30_emulation', ['unit', 'x86-core-soft']));
const row = { id: 'x64-default', arch: 'x64', tree: 'shared' };
const graphs = graphsForApp([row, row], 'mypc110');
assert.equal(graphs.size, 1);
assert.deepEqual(graphs.get(row.id).required, ['unit', 'integration']);

const { outward, affected, selection } = require('../../tools/shared/layers.js');
const manifest = 'src/ibmpc-hardware/MANIFEST.sha256';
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
    const file = 'src/ibmpc-hardware/' + source;
    assert.deepEqual(affected([file, manifest]), ['ibmpc-hardware', ...consumers]);
    assert(affected([file, manifest, 'src/ibmpc-hardware/board-base/hdc.c']).includes('runos'));
}
assert(affected([manifest]).includes('runos'));

for (const app of apps) {
    assert.deepEqual(outward([app]), [app]);
    assert.deepEqual(affected(['src/app-' + (app === 'nxvm' ? 'default' : app.replace(/^my/, '')) + '/main.c']), [app]);
}
const soft = outward(['x86-core-soft']);
const whp = outward(['x86-core-whp']);
assert(!soft.includes('runos') && whp.includes('runos'));
assert(!selection(['x86-core-soft']).softOnly.includes('runos'));
for (const root of ['runos', 'ibmpc-hardware', 'x86-core-base', 'x86-core-whp'])
    assert(outward(['x86-core-soft', root]).includes('runos'));
assert(!soft.includes('x86-core-whp') && !whp.includes('x86-core-soft'));
assert(soft.includes('myraidenii') && !whp.includes('myraidenii'));
assert(!soft.includes('lib') && !whp.includes('emulator'));
assert(!outward(['ibmpc-hardware']).includes('x86-core-base'));
assert.deepEqual(new Set(outward(['ibmpc-machine']).filter(a => apps.includes(a))), new Set(apps.slice(0, 5)));
assert(outward(['ibmpc-hardware']).includes('runos'));
assert.deepEqual(new Set(outward(['lib']).filter(a => apps.includes(a))), new Set(apps));
assert.deepEqual(affected(['src/app-nes/a.c', 'tools/shared/entry.js']), []);
assert.deepEqual(new Set(affected(['test/integration/pc/desktop/desktop_native.c'])),
    new Set(['myob300', 'mypc110']));
assert.deepEqual(new Set(affected(['test/integration/pc/diagnostic/nxvm_deployed_boot_probe.c'])),
    new Set(['nxvm', 'my5160', 'my5170']));

const { receivers, ownerTrees, preflightProofs } = require('../../tools/shared/qualification.js');
const { ab, cd } = require('../../tools/shared/owners.js');
assert.deepEqual(receivers(row.id, 'mypc110'), ['mypc110']);
assert.deepEqual(receivers('x64-common', undefined, ['lib']), ['lib']);
assert.deepEqual(receivers('x64-xt', undefined, undefined, [], []), ['my5160']);
const narrow = receivers('x86-default', undefined, undefined, [], []);
assert(!narrow.includes('x86-core-whp'));
assert(narrow.includes('platform'));
for (const width of ['x64', 'x86']) {
    const shared = receivers(width + '-common', undefined, ab);
    assert.deepEqual(shared, ['lib', 'kvm', 'emulator', 'host', 'x86-debug', 'ibmpc-product']);
    const machines = receivers(width + '-common', undefined, cd);
    assert.equal(machines.length, width === 'x64' ? 5 : 4);
    assert(machines.every(m => !shared.includes(m) && m !== 'platform' && m !== 'repository'));
}
for (const dual of ['host', 'nxvm', 'mynes', 'myraidenii', 'my5160', 'my5170']) assert(narrow.includes(dual));
const canonical = ['default', 'xt', 'at', 'runos'].flatMap(key =>
    receivers('x64-' + key, undefined, undefined, [], []));
assert.deepEqual(new Set(canonical), new Set([...apps, 'host', 'repository', 'platform', 'lib', 'kvm', 'emulator',
    'x86-debug', 'ibmpc-product', 'x86-core-base', 'x86-core-soft', 'x86-core-whp', 'ibmpc-hardware', 'ibmpc-machine']));
assert.equal(new Set(canonical).size, canonical.length);
const native = receivers(row.id, undefined, undefined, whp, [{ ...row, app: 'nxvm', whp: true }]);
assert(!native.includes('ibmpc-machine') && native.includes('platform') && native.includes('x86-core-whp'));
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
    const name = 'exe-nxvm.services';
    const host = row.id + '.host';
    const trees = new Map([[host, row]]);
    const command = ['cmake', '-DWIDTH=64', '-P', 'verify_services.cmake'];
    const registrations = new Map([[host, new Map([[name, { command }]])]]);
    const chosen = [{ id: host, group: 'unit', name }];
    const binary = path.join(tree, 'linked.exe');
    fs.writeFileSync(binary, 'linked');
    const proof = { name, task: 'nxvm64.exe-services', invocation: [...command] };
    const candidate = { id: row.id, binary, digest: require('../../tools/shared/publication.js').hash(binary), proof };
    const audit = () => preflightProofs([candidate], chosen, trees, registrations);
    assert.deepEqual(audit(), { pending: [], proven: [{ id: host, name, task: proof.task }] });
    command[1] = '-DWIDTH=32';
    assert.deepEqual(audit(), { pending: chosen, proven: [] });
    command[1] = '-DWIDTH=64';
    fs.writeFileSync(binary, 'stale');
    assert.throws(audit, /Changed preflight image/);
} finally {
    fs.rmSync(tree, { recursive: true });
}
