'use strict';

// Product-level consumption includes test support. Soft and WHP are peers.
// Test-only edges (notably the PC110 desktop probe) never propagate back
// through the package graph.
const consumers = {
    lib: ['kvm', 'x86-core-base', 'ibmpc-machine', 'mynes', 'myraidenii'],
    kvm: ['emulator', 'ibmpc-hardware'],
    emulator: ['ibmpc-machine', 'x86-debug', 'mynes', 'myraidenii'],
    'x86-debug': ['ibmpc-product', 'ibmpc-machine'],
    'ibmpc-product': ['ibmpc-machine', 'runos'],
    'x86-core-base': ['x86-core-soft', 'x86-core-whp'],
    'x86-core-soft': ['ibmpc-hardware', 'myraidenii'],
    'x86-core-whp': ['nxvm', 'myob300', 'mypc110', 'runos'],
    'ibmpc-hardware': ['ibmpc-machine', 'runos'],
    'ibmpc-machine': ['nxvm', 'my5160', 'my5170', 'myob300', 'mypc110']
};
const apps = new Set(Object.values(consumers).flat().filter(k => !Object.hasOwn(consumers, k)));

// Profiles and ownership records retain their independent product IDs.
const imageStem = app => app === 'nxvm' ? 'default' : app.replace(/^my/, '');
const component = app => app === 'host' ? 'exe-nxvm' : 'app-' + imageStem(app);
const byComponent = new Map([...apps].map(app => [component(app), app]));
const backend = name => byComponent.get(name);
// CLI names describe components, independent of the installed DLL filename.
function products(names) {
    const all = ['host', ...apps];
    if (!names.length) return all;
    const ids = names.map(name => all.find(id => name === component(id) || name === id));
    if (ids.includes(undefined) || new Set(ids).size !== ids.length)
        throw Error('Expected distinct exe-nxvm or app-* targets: ' + names);
    return ids;
}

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
        if (path[0] === 'docs' || path[0] === 'assets') continue;
        // The desktop reader and its JS driver serve both portable machines.
        if (/^test\/app-ob300\/integration\/desktop_(native\.c|probe\.js)$/.test(file))
            owners.add('mypc110');
        if (/^test\/app-default\/diagnostic\/product\//.test(file))
            for (const pc of ['my5160', 'my5170']) owners.add(pc);
        if (['src', 'test'].includes(path[0])) {
            if (Object.hasOwn(consumers, path[1])) owners.add(path[1]);
            else if (byComponent.has(path[1])) owners.add(backend(path[1]));
            else return [];
        } else if (['cmake', 'tools'].includes(path[0]) && path[1] === 'runos') owners.add('runos');
        else return [];
    }
    return [...owners];
}

// Preserve the reason for reaching each dual-backend receiver. An App
// or board root contributes both variants even in a mixed change.
function selection(owners) {
    owners = owners.map(owner => backend(owner) || owner);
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
    const paths = files.filter(file => !file.startsWith('docs/') && !file.startsWith('assets/') &&
        file !== 'src/ibmpc-hardware/MANIFEST.sha256');
    const apps = new Set();
    for (const path of paths) {
        if (!path.startsWith('src/ibmpc-hardware/')) return selection(roots(files));
        const match = hardware.find(([pattern]) => pattern.test(path.slice('src/ibmpc-hardware/'.length)));
        if (!match) return selection(roots(files));
        for (const app of match[1]) apps.add(app);
    }
    return apps.size ? { layers: ['ibmpc-hardware', ...apps] } : selection(roots(files));
}

const affected = files => changes(files).layers;
module.exports = { products, changes, outward, affected, apps, roots, selection, imageStem, component, backend };

if (require.main === module) {
    const { cmake } = require('./cmake.js');
    const { layers, whpOnly = [], softOnly = [] } = selection([process.argv[2]]);
    const product = layers.length === 1 ? layers[0] : 'all';
    const result = require('node:child_process').spawnSync(require('./desktop.js').desktop(),
        [cmake, '-DPRODUCT=' + product, '-DLAYERS=' + layers.join(';'),
            '-DWHP_ONLY=' + whpOnly.join(';'), '-DSOFT_ONLY=' + softOnly.join(';'), '-P', 'cmake/BuildProducts.cmake'],
        { stdio: 'inherit', windowsHide: true });
    process.exitCode = result.status ?? 1;
}
