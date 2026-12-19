'use strict';

// Bind generated product declarations to the actual checked-out release.
const fs = require('node:fs');
const path = require('node:path');
const { inspect } = require('./publication.js');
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

function refresh(dir, rows) {
    const initial = fs.existsSync(path.join(dir, 'initial.txt')) ? candidates(dir, 'initial') : [];
    const proofs = [];
    for (const line of read(path.join(dir, 'stamps.txt')).trim().split(/\r?\n/)) {
        const [id, tree, key] = line.split('|');
        const group = rows.filter(row => row.id === id && row.tree === tree);
        if (!group.length || !/^[a-f0-9]{64}$/.test(key)) throw Error('Unexpected stamp graph');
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
