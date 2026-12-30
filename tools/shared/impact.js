'use strict';

// HEAD only inventories pending edits when no receipt exists. This forces full coverage.
// Use --no-renames so moves across an ownership boundary expand the scope.
const { git, head } = require('./handoff.js');
const { hash } = require('./publication.js');
const fs = require('node:fs');
const split = value => value.split('\0').filter(Boolean);

// The build and delivery tools own the install matrix. Neither executable
// links this inventory. Include newly admitted files before first publication.
function receiverFiles() {
    const { apps, outward } = require('./layers.js');
    const hardware = outward(['x86-core-whp']);
    return ['assets/nxvm32.exe', 'assets/nxvm64.exe', ...[...apps].flatMap(app => [
        ...(app === 'runos' ? [] : ['32', '64']),
        ...(hardware.includes(app) ? ['whp'] : [])
    ].map(suffix => 'assets/' + app + suffix + '.dll'))].sort();
}

function receiverOwner(file) {
    if (/^assets\/nxvm(32|64)\.exe$/.test(file)) return 'host';
    return /^assets\/([a-z0-9]+?)(?:32|64|whp)\.dll$/.exec(file)?.[1];
}

function receivers(changed, all, delivery, reliable, from) {
    const { changes, selection } = require('./layers.js');
    const scope = !from && delivery && reliable ? changes(changed) : selection(from ? [from] : []);
    const { layers, whpOnly = [], softOnly = [] } = scope;
    const product = layers.length === 1 ? layers[0] : 'all';
    const outputs = all.filter(file => {
        const app = receiverOwner(file);
        const native = file.endsWith('whp.dll');
        if (app === 'host') return !layers.length || layers.some(k => ['lib', 'kvm', 'emulator'].includes(k));
        return (!layers.length || layers.includes(app)) && !(native ? softOnly : whpOnly).includes(app);
    });
    return { product, ...scope, outputs };
}

function impact(base, delivery, from, requested) {
    const baseProof = require('./baseline.js').selectBase(base);
    const baseline = baseProof.baseline || head();
    console.log('Scope baseline:', baseProof.reason);
    if (!/^[a-f0-9]{40}$/.test(baseline)) throw new Error('Expected full accepted base ID');
    // Automatic receipts already prove ancestry, fallback is HEAD itself.
    if (baseProof.explicit) git('merge-base', '--is-ancestor', baseline, 'HEAD');
    const inventory = split(git('ls-files', '--cached', '--others', '--exclude-standard', '-t', '-z'));
    const all = receiverFiles();
    for (const entry of inventory) {
        const file = entry.slice(2);
        if (/^assets\/[^/]+\.(exe|dll)$/i.test(file) && !all.includes(file))
            throw Error('Unexpected release image: ' + file);
    }
    const changed = [...new Set([
        ...split(git('diff', '--no-renames', '--name-only', '-z', baseline)),
        ...split(git('diff', '--no-renames', '--name-only', '--cached', '-z', baseline)),
        ...inventory.filter(f => f[0] === '?').map(f => f.slice(2))
    ])].sort();
    let scope = receivers(changed, all, delivery, baseProof.reliable, from);
    const assets = changed.filter(f => all.includes(f));
    if (delivery && baseProof.reliable && assets.length) {
        const candidate = receivers(changed.filter(f => !assets.includes(f)), all, true, true);
        const pending = require('./baseline.js').pendingOutputs(baseline, candidate.outputs);
        if (candidate.layers.length && assets.every(f => pending.includes(f))) {
            scope = { ...candidate, pending };
            console.log('Rebuilding matching pending outputs', pending);
        } else {
            console.log('Pending output proof missing or changed. Checking full repository.');
            scope = receivers([], all, true, false);
        }
    }
    if (requested) {
        const { apps } = require('./layers.js');
        const privateChange = scope.product === requested && scope.layers.length === 1;
        if (!apps.has(requested) || !baseProof.reliable ||
            (!privateChange && changed.some(file => !file.startsWith('docs/'))))
            throw Error('Cannot isolate ' + requested + '. Use delivery.cmd full. ' + baseProof.reason);
        if (!privateChange) scope = receivers([], all, true, true, requested);
    }
    const { layers, outputs } = scope;
    if (delivery && layers.length) {
        const { trees } = JSON.parse(fs.readFileSync('tools/nxvm/shared_baseline.json'));
        const dirs = Object.keys(trees);
        if (!dirs.length) throw new Error('Empty freeze');
        const hashes = git('rev-parse', ...dirs.map(dir => 'HEAD:' + dir)).split(/\r?\n/);
        for (const [index, dir] of dirs.entries())
            if (hashes[index] !== trees[dir]) throw new Error('Changed frozen tree: ' + dir);
    }
    const excluded = all.filter(f => !outputs.includes(f));
    const preserved = Object.fromEntries(excluded.map(f => [f, fs.existsSync(f) ? hash(f) : null]));
    return { baseline: baseProof.baseline, baseProof, changed, ...scope, preserved };
}

// Reject stale changed entries before assembling receivers. The full
// package verifier remains responsible for order and directory coverage.
function preflight(changed) {
    const roots = new Map();
    for (const file of changed) {
        const match = file.match(/^((?:src|test)\/[^/]+)\/(.+)$/);
        if (!match) continue;
        const [, root, name] = match;
        const manifest = root + '/MANIFEST.sha256';
        if (!fs.existsSync(manifest) || name === 'MANIFEST.sha256') continue;
        if (!roots.has(root)) {
            const lines = fs.readFileSync(manifest, 'utf8').trimEnd().split(/\r?\n/).slice(1);
            roots.set(root, new Map(lines.map(line => [line.slice(66), line.slice(0, 64)])));
        }
        const actual = fs.existsSync(file) ? hash(file).toUpperCase() : undefined;
        if (roots.get(root).get(name) !== actual) throw Error('Update ' + manifest + ' for ' + name);
    }
}

function protect(state) {
    for (const [file, before] of Object.entries(state.preserved))
        if ((fs.existsSync(file) ? hash(file) : null) !== before)
            throw new Error('Unrelated release changed: ' + file);
}

module.exports = { impact, protect, preflight, receivers, receiverOwner, receiverFiles };
