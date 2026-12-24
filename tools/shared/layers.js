'use strict';

// Product-level consumption includes test support. Soft and WHP are peers.
// Test-only edges (notably the PC110 desktop probe) never propagate back
// through the package graph.
const consumers = {
    lib: ['kvm', 'x86-core-base', 'nxvm-product', 'mynes', 'myraidenii'],
    kvm: ['emulator', 'nxvm-hardware'],
    emulator: ['nxvm-machine', 'nxvm-product', 'x86-debug', 'mynes', 'myraidenii'],
    'x86-debug': ['ibmpc-product', 'nxvm-machine'],
    'ibmpc-product': ['nxvm-product', 'runos'],
    'x86-core-base': ['x86-core-soft', 'x86-core-whp'],
    'x86-core-soft': ['nxvm-hardware', 'myraidenii'],
    'x86-core-whp': ['nxvm', 'myob300', 'mypc110', 'runos'],
    'nxvm-hardware': ['nxvm-machine', 'runos'],
    'nxvm-machine': ['nxvm-product'],
    'nxvm-product': ['nxvm', 'my5160', 'my5170', 'myob300', 'mypc110']
};
const apps = new Set(Object.values(consumers).flat().filter(k => !Object.hasOwn(consumers, k)));

function outward(roots) {
    const selected = new Set(roots);
    for (const owner of selected) {
        if (apps.has(owner)) continue;
        if (!Object.hasOwn(consumers, owner)) throw Error('Unknown owner: ' + owner);
        for (const next of consumers[owner]) selected.add(next);
    }
    return [...selected];
}

function roots(files) {
    const owners = new Set();
    for (const file of files) {
        const path = file.split('/');
        if (path[0] === 'docs') continue;
        if (path[0] === 'assets' && path[1] !== 'runos') return [];
        if (/^(src|test)\/app-(nxvm|my5160|my5170)\/(CMakeLists\.txt|firmware\/|integration\/)/.test(file))
            for (const pc of ['nxvm', 'my5160', 'my5170']) owners.add(pc);
        if (file === 'test/app-myob300/integration/desktop_native.c') owners.add('mypc110');
        if (['src', 'test'].includes(path[0])) {
            if (Object.hasOwn(consumers, path[1])) owners.add(path[1]);
            else if (path[1].startsWith('app-') && apps.has(path[1].slice(4))) owners.add(path[1].slice(4));
            else return [];
        } else if (['cmake', 'tools'].includes(path[0]) && path[1] === 'runos') owners.add('runos');
        else if (path[0] === 'assets' && apps.has(path[1])) owners.add(path[1]);
        else return [];
    }
    return [...owners];
}

// Preserve the reason for reaching each dual-backend receiver. An App
// or board root contributes both variants even in a mixed change.
function selection(owners) {
    const layers = outward(owners);
    const unrestricted = outward(owners.filter(k => !['x86-core-soft', 'x86-core-whp'].includes(k)));
    const dual = consumers['x86-core-whp'].filter(app => !unrestricted.includes(app));
    const soft = layers.includes('x86-core-soft');
    const whp = layers.includes('x86-core-whp');
    if (soft === whp || !dual.length) return { layers };
    return { layers, [whp ? 'whpOnly' : 'softOnly']: dual };
}

// An optional implementation participates in the package tests and only
// reaches products that bind it. Unknown paths retain normal propagation.
const hardware = [
    [/^(board-base|chips\/hdc)\/ata_dma\.c$/, ['runos']],
    [/^(board-xt\/|chips\/(xtkeyboard|ppi8255)\/|board-base\/xt_binding(_interface)?\.[ch]$)/, ['my5160']],
    [/^(board-base|chips\/hdc)\/xebec\.c$/, ['my5160']],
    [/^(board-base|chips\/hdc)\/wd1003\.c$/, ['my5170']],
    [/^chips\/video\/cga\.c$/, ['my5160', 'my5170', 'nxvm']]
];

function changes(files) {
    const paths = files.filter(file => !file.startsWith('docs/') &&
        file !== 'src/nxvm-hardware/MANIFEST.sha256');
    const apps = new Set();
    for (const path of paths) {
        if (!path.startsWith('src/nxvm-hardware/')) return selection(roots(files));
        const match = hardware.find(([pattern]) => pattern.test(path.slice('src/nxvm-hardware/'.length)));
        if (!match) return selection(roots(files));
        for (const app of match[1]) apps.add(app);
    }
    return apps.size ? { layers: ['nxvm-hardware', ...apps] } : selection(roots(files));
}

const affected = files => changes(files).layers;
module.exports = { changes, outward, affected, apps, roots, selection };

if (require.main === module) {
    const { cmake } = require('./cmake.js');
    const { layers, whpOnly = [], softOnly = [] } = selection([process.argv[2]]);
    const product = layers.length === 1 ? layers[0] : 'all';
    const result = require('node:child_process').spawnSync(cmake,
        ['-DPRODUCT=' + product, '-DLAYERS=' + layers.join(';'),
            '-DWHP_ONLY=' + whpOnly.join(';'), '-DSOFT_ONLY=' + softOnly.join(';'), '-P', 'cmake/BuildProducts.cmake'],
        { stdio: 'inherit', windowsHide: true });
    process.exitCode = result.status ?? 1;
}
