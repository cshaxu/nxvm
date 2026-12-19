'use strict';

// HEAD only inventories pending edits when no receipt exists. This forces full coverage.
// Use --no-renames so moves across an ownership boundary expand the scope.
const { git, head } = require('./handoff.js');
const { hash } = require('./publication.js');
const fs = require('node:fs');
const split = value => value.split('\0').filter(Boolean);

function receivers(changed, all, delivery, reliable, from) {
    const { affected, outward } = require('./layers.js');
    const layers = from ? outward([from]) : delivery && reliable ? affected(changed) : [];
    const product = layers.length === 1 ? layers[0] : 'all';
    const outputs = all.filter(f => !layers.length || layers.includes(f.split('/')[1]));
    return { product, layers, outputs };
}

function impact(base, delivery, from) {
    const baseProof = require('./baseline.js').selectBase(base);
    const baseline = baseProof.baseline || head();
    console.log('Scope baseline:', baseProof.reason);
    if (!/^[a-f0-9]{40}$/.test(baseline)) throw new Error('Expected full accepted base ID');
    // Automatic receipts already prove ancestry, fallback is HEAD itself.
    if (baseProof.explicit) git('merge-base', '--is-ancestor', baseline, 'HEAD');
    const inventory = split(git('ls-files', '--cached', '--others', '--exclude-standard', '-t', '-z'));
    const all = inventory.filter(f => f[0] !== '?').map(f => f.slice(2))
        .filter(f => /^assets\/[^/]+\/[^/]+\.exe$/.test(f));
    const changed = [...new Set([
        ...split(git('diff', '--no-renames', '--name-only', '-z', baseline)),
        ...split(git('diff', '--no-renames', '--name-only', '--cached', '-z', baseline)),
        ...inventory.filter(f => f[0] === '?').map(f => f.slice(2))
    ])].sort();
    const { product, layers, outputs } = receivers(changed, all, delivery, baseProof.reliable, from);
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
    return { baseline: baseProof.baseline, baseProof, changed, product, layers, outputs, preserved };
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

module.exports = { impact, protect, preflight, receivers };
