'use strict';

// Bind generated product declarations to the actual checked-out release.
const fs = require('node:fs');
const path = require('node:path');
const { hash, inspect } = require('./publication.js');
const read = file => fs.readFileSync(file, 'utf8');
const banners = { nxvm: "Neko's x86 Virtual Machine", mydeskpro386: 'MyDeskPro386',
    mypc110: 'MyPC110', myob300: 'MyOB300', mynes: 'MyNES', myraidenii: 'MyRaidenII', runos: 'RunOS' };

function identity(app) {
    const banner = banners[app] || 'My' + app.slice(2);
    if (app === 'runos')
        return { banner, revision: read('src/app-runos/product/main.c').match(/\.banner = "RunOS ([\d.]+)/)[1] };
    const header = ['mynes', 'myraidenii'].includes(app) ?
        'src/app-' + app + '/product/version_interface.h' : 'src/x86-nxvm/product/version.h';
    return { banner, revision: read(header).match(/_PRODUCT_VERSION "([\d.]+)"/)[1] };
}

function candidates(dir, phase) {
    const rows = read(path.join(dir, phase + '.txt')).trim().split(/\r?\n/);
    return rows.map(line => {
        const [id, tree, profile, app, binary, filename, from, to, digest] = line.split('|');
        const [arch] = id.split('-');
        const whp = app === 'runos' || filename.endsWith('_whp.exe');
        const { banner, revision } = identity(app);
        const suffix = app === 'mypc110' ? '' : '_' + revision.replaceAll('.', '_');
        const expected = app === 'runos' ? 'runos.exe' : app + suffix + '_' + (whp ? 'whp' : arch) + '.exe';
        if (!/^[a-z0-9]+$/.test(app) || filename !== expected ||
            !tree.startsWith(path.resolve('build/.ninja').replaceAll('\\', '/') + '/') ||
            !binary.startsWith(tree + '/') || path.relative(tree, binary).startsWith('..'))
            throw new Error('Unexpected candidate: ' + line);
        const source = phase === 'initial' ? path.join(dir, id + '-' + app + '-' + digest + '.exe') : binary;
        const info = inspect(source, arch, whp, Number(from) * 1000, Number(to) * 1000 + 999);
        const data = fs.readFileSync(source);
        if (info.digest !== digest || ![revision, banner].every(s =>
            data.includes(s) || data.includes(Buffer.from(s, 'utf16le'))))
            throw new Error('Release identity mismatch: ' + source);
        return { id, tree, profile, app, arch, whp, banner, revision, source,
            target: 'assets/' + app + '/' + filename, ...info };
    });
}

// Keep Release stamp commissioning separate from test/configure discovery.
// The generated edges bind actual target dependencies, while Ninja expands
// only the touch, entry compile and selected link recipes for this release.
function stampMechanism(tree, id, profile, ninja, tools, ...apps) {
    const cache = read(path.join(tree, 'CMakeCache.txt'));
    const linker = cache.match(/^CMAKE_LINKER:FILEPATH=(.+)$/m)[1];
    const edges = read(path.join(tree, 'build.ninja')).match(/^build .+$/gm);
    const targets = [];
    const products = apps.map(app => {
        const variants = read(path.join(tree, 'candidate-' + app + '.txt')).trim().split(/\r?\n/);
        const outputs = variants.map(line => path.relative(tree, line.split('|')[0]).replaceAll('\\', '/'));
        const source = 'src/app-' + app + (['runos', 'myraidenii', 'mynes'].includes(app) ? '/product' : '') + '/main.c';
        const entry = edges.find(line => line.includes('/' + source + ' | ') && line.includes(app + '.stamp '));
        const match = entry?.match(/^build (.+?): C_COMPILER__\S+_Release .+? \| (\S+\.stamp) /);
        if (!match) throw Error('Missing Release stamp dependency: ' + id + '/' + app);
        const [, object, stamp] = match;
        targets.push(stamp, object, ...outputs);
        const wiring = edges.filter(line => {
            const target = line.slice(6, line.indexOf(': ')).split(' | ')[0];
            return target === object || outputs.includes(target) ||
                target.endsWith('candidate-' + app) || target.endsWith(app + '-build-stamp') ||
                target.endsWith(' ' + stamp);
        });
        return { app, source, digest: hash(source), variants, wiring };
    });
    const commands = require('node:child_process').execFileSync(ninja,
        ['-C', tree, '-t', 'commands', '-s', ...targets], { encoding: 'utf8', windowsHide: true });
    return JSON.stringify({ format: 1, tree, id, profile, ninja, tools, linker, linkerHash: hash(linker),
        declaration: hash('cmake/PublishProducts.cmake'), epoch: process.env.SOURCE_DATE_EPOCH,
        products, commands });
}

if (require.main === module) process.stdout.write(stampMechanism(...process.argv.slice(2)));

function refresh(dir, rows) {
    const initial = fs.existsSync(path.join(dir, 'initial.txt')) ? candidates(dir, 'initial') : [];
    const proofs = [];
    for (const line of read(path.join(dir, 'stamps.txt')).trim().split(/\r?\n/)) {
        const [id, tree, key] = line.split('|');
        const group = rows.filter(row => row.id === id && row.tree === tree);
        if (!group.length || hash(path.join(dir, id + '-stamp.txt')) !== key)
            throw Error('Unexpected stamp graph: ' + id);
        const file = path.join(tree, 'stamp-' + key + '.json');
        const first = initial.filter(row => row.id === id);
        const proof = first.length ? { key, source: path.basename(dir), pairs: group.map(row => ({
            target: row.target, before: first.find(i => i.target === row.target), after: row
        })) } : JSON.parse(read(file));
        if (proof.key !== key || proof.pairs.length !== group.length) throw Error('Missing stamp evidence');
        for (const [i, row] of group.entries()) {
            const { before, after } = proof.pairs[i];
            if (before.target !== row.target || after.target !== row.target ||
                !(before.stamp < after.stamp) || before.digest === after.digest ||
                (!first.length && !(after.stamp < row.stamp)))
                throw Error('Cached build failed to refresh ' + row.target);
        }
        if (first.length) fs.writeFileSync(file, JSON.stringify(proof));
        proofs.push(proof);
    }
    if (proofs.flatMap(p => p.pairs).length !== rows.length) throw Error('Incomplete refresh proof');
    fs.writeFileSync(path.join(dir, 'stamps.json'), JSON.stringify(proofs));
}

function matrix(dir, delivery, outputs) {
    const rows = candidates(dir, 'final');
    const names = rows.map(row => row.target).sort();
    if (JSON.stringify(names) !== JSON.stringify([...outputs].sort()))
        throw new Error('Receiver set differs from reviewed Git inventory: ' + names);
    if (delivery) refresh(dir, rows);
    return rows;
}

module.exports = { matrix, identity };
