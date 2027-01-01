'use strict';

// Product-level consumption includes test support. Soft and WHP are peers.
// Test-only edges (notably the PC110 desktop probe) never propagate back
// through the package graph.
const catalog = require('../../cmake/Products.json');
const apps = new Set(Object.keys(catalog.products));
const consumers = Object.fromEntries([...catalog.ab, ...catalog.cd].map(id => [id, []]));
for (const [consumer, providers] of Object.entries(catalog.uses))
    for (const provider of providers) consumers[provider].push(consumer);
for (const [app, { uses }] of Object.entries(catalog.products))
    for (const provider of uses) consumers[provider].push(app);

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

function closure(roots) {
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
        const fixtures = catalog.fixtures[path.slice(0, 4).join('/')];
        if (fixtures) {
            for (const app of fixtures) owners.add(app);
            continue;
        }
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
    const layers = closure(owners);
    const soft = layers.includes('x86-core-soft');
    const whp = layers.includes('x86-core-whp');
    if (soft === whp) return { layers };
    const unrestricted = closure(owners.filter(k => !['x86-core-soft', 'x86-core-whp'].includes(k)));
    // Hardware's own Soft fixtures do not make WHP-only Apps Soft consumers.
    const restricted = consumers['x86-core-whp'].filter(app => !unrestricted.includes(app));
    const selected = layers.filter(app => whp || !restricted.includes(app) ||
        catalog.products[app].variants.some(variant => variant !== 'whp'));
    const variants = restricted.filter(app => selected.includes(app));
    if (!variants.length) return { layers: selected };
    return { layers: selected, [whp ? 'whpOnly' : 'softOnly']: variants };
}

const outward = owners => selection(owners).layers;

// An optional implementation participates in the package tests and only
// reaches products that bind it. Unknown paths retain normal propagation.
const hardware = catalog.hardware.map(([pattern, targets]) => [new RegExp(pattern), targets]);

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
