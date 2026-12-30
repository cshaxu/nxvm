'use strict';

// Bind generated product declarations to the actual checked-out release.
const fs = require('node:fs');
const path = require('node:path');
const { hash, inspect } = require('./publication.js');
const read = file => fs.readFileSync(file, 'utf8');
const banners = { nxvm: "Neko's x86 Virtual Machine",
    mypc110: 'MyPC110', myob300: 'MyOB300', mynes: 'MyNES', myraidenii: 'MyRaidenII', runos: 'RunOS' };

function identity(app) {
    if (app === 'host') return { banner: 'nxvm:', revision: 'nxvm_backend_query' };
    const banner = banners[app] || 'My' + app.slice(2);
    const separate = ['mynes', 'myraidenii'].includes(app);
    const header = app === 'runos' ? 'src/app-runos/product/main.c' : separate ?
        'src/app-' + app + '/product/version_interface.h' : 'src/nxvm-product/composition/version.h';
    const version = app === 'runos' ? /\.banner = "RunOS ([\d.]+)"/ : separate ? /_PRODUCT_VERSION "([\d.]+)"/ :
        /^#define NXVM_PRODUCT_COMPOSITION_VERSION "([\d.]+)"$/m;
    const match = read(header).match(version);
    if (!match) throw new Error('Missing release version in ' + header);
    return { banner, revision: match[1] };
}

function candidates(dir, phase) {
    const rows = read(path.join(dir, phase + '.txt')).trim().split(/\r?\n/);
    return rows.map(line => {
        const [id, tree, profile, app, binary, filename, from, to, digest] = line.split('|');
        const [arch] = id.split('-');
        const whp = filename.endsWith('whp.dll');
        const { banner, revision } = identity(app);
        const width = arch === 'x86' ? '32' : '64';
        const expected = app === 'host' ? 'nxvm' + width + '.exe' : app + (whp ? 'whp' : width) + '.dll';
        if ((whp && (arch !== 'x64' || !['nxvm', 'mypc110', 'myob300', 'runos'].includes(app))) ||
            (app === 'runos' && !whp) || !/^[a-z0-9]+$/.test(app) || filename !== expected ||
            !tree.startsWith(path.resolve('build/.ninja').replaceAll('\\', '/') + '/') ||
            !binary.startsWith(tree + '/') || path.relative(tree, binary).startsWith('..'))
            throw new Error('Unexpected candidate: ' + line);
        const source = phase === 'initial' ? path.join(dir, id + '-' + app + '-' + digest + path.extname(filename)) :
            path.resolve(require('./temp.js').current, 'products', arch, app, filename);
        if (phase !== 'initial' && hash(binary) !== digest) throw Error('Changed linked candidate: ' + binary);
        const info = inspect(source, arch, whp, Number(from) * 1000, Number(to) * 1000 + 999);
        const data = fs.readFileSync(source);
        if (info.digest !== digest || ![revision, banner].every(s =>
            data.includes(s) || data.includes(Buffer.from(s, 'utf16le'))))
            throw new Error('Release identity mismatch: ' + source);
        return { id, tree, profile, app, binary, arch, whp, banner, revision, source,
            target: 'assets/' + filename, ...info };
    });
}

// Keep Release stamp commissioning separate from test/configure discovery.
// The generated edges bind actual target dependencies, while Ninja expands
// only the touch, entry compile and selected link recipes for this release.
function stampMechanism(tree, ninja, tools, ...products) {
    const cache = read(path.join(tree, 'CMakeCache.txt'));
    const linker = cache.match(/^CMAKE_LINKER:FILEPATH=(.+)$/m)[1];
    const edges = read(path.join(tree, 'build.ninja')).match(/^build .+$/gm);
    const common = { format: 3, tree, ninja, tools, linker, linkerHash: hash(linker),
        verifier: hash(__filename),
        inspector: hash(require.resolve('./publication.js')), epoch: process.env.SOURCE_DATE_EPOCH };
    const variants = products.flatMap(product => {
        const [id, profile, app] = product.split('|');
        const declaration = hash(app === 'host' ? 'src/app-host/CMakeLists.txt' : 'cmake/PublishProducts.cmake');
        const source = 'src/app-' + app + (['runos', 'myraidenii', 'mynes'].includes(app) ? '/product' : '') + '/main.c';
        const entry = edges.find(line => line.includes('/' + source + ' | ') && line.includes(app + '.stamp '));
        const match = entry?.match(/^build (.+?): C_COMPILER__\S+_Release .+? \| (\S+\.stamp) /);
        if (!match) throw Error('Missing Release stamp dependency: ' + id + '/' + app);
        const [, object, stamp] = match;
        return read(path.join(tree, 'candidate-' + app + '.txt')).trim().split(/\r?\n/).map(variant => {
            const [binary, filename] = variant.split('|');
            const target = path.relative(tree, binary).replaceAll('\\', '/');
            const wiring = edges.filter(line => {
                const lhs = line.slice(6, line.indexOf(': ')).split(' | ')[0];
                return lhs === object || lhs.split(' ').includes(target) || lhs.endsWith(app + '-build-stamp') ||
                    lhs.endsWith(' ' + stamp);
            });
            return { ...common, declaration, id, profile, app, source, digest: hash(source), filename, target,
                wiring, steps: [stamp, object, target] };
        });
    });
    // Ninja expands one direct recipe per distinct output, in argument order.
    const targets = [...new Set(variants.flatMap(v => v.steps))];
    const lines = require('node:child_process').execFileSync(ninja,
        ['-C', tree, '-t', 'commands', '-s', ...targets],
        { encoding: 'utf8', windowsHide: true, maxBuffer: 16 * 1024 * 1024 }).trimEnd().split(/\r?\n/);
    if (lines.length !== targets.length) throw Error('Unexpected stamp recipe count for ' + tree);
    const recipes = new Map(targets.map((target, i) => [target, lines[i]]));
    return variants.map(({ steps, ...variant }) => ({
        ...variant, commands: steps.map(output => recipes.get(output))
    }));
}
function proofKey(record) {
    return require('node:crypto').createHash('sha256').update(JSON.stringify(record)).digest('hex');
}

function refresh(dir, rows) {
    const initial = fs.existsSync(path.join(dir, 'initial.txt')) ? candidates(dir, 'initial') : [];
    const manifests = new Map();
    const proofs = rows.map(row => {
        if (!manifests.has(row.arch))
            manifests.set(row.arch, JSON.parse(read(path.join(dir, row.arch + '-stamp.txt'))));
        const records = manifests.get(row.arch);
        const record = records.find(r => r.id === row.id && r.tree === row.tree &&
            r.app === row.app && r.filename === path.basename(row.target));
        if (!record) throw Error('Missing mechanism: ' + row.target);
        const key = proofKey(record);
        const file = path.join(row.tree, 'stamp-' + key + '.json');
        const prior = initial.find(i => i.target === row.target);
        const proof = prior ? { key, source: path.basename(dir), pairs: [{ target: row.target, before: prior, after: row }] }
            : JSON.parse(read(file));
        const [{ before, after }] = proof.pairs;
        if (proof.key !== key || proof.pairs.length !== 1 || before.target !== row.target ||
            after.target !== row.target || !(before.stamp < after.stamp) || before.digest === after.digest ||
            (!prior && !(after.stamp < row.stamp))) throw Error('Cached build failed to refresh ' + row.target);
        if (prior) fs.writeFileSync(file, JSON.stringify(proof));
        return proof;
    });
    fs.writeFileSync(path.join(dir, 'stamps.json'), JSON.stringify(proofs));
}

if (require.main === module) {
    const [file, ...args] = process.argv.slice(2);
    const records = stampMechanism(...args);
    fs.writeFileSync(file, JSON.stringify(records));
    for (const record of records) {
        if (!fs.existsSync(path.join(record.tree, 'stamp-' + proofKey(record) + '.json')))
            console.log(record.target);
    }
}

// Check each generated graph once, before it can supply a release candidate.
function verifyCompilerPolicy(tree) {
    if (/^experiments([\\/]|$)/i.test(path.relative('build/.ninja', tree)) ||
        /^REPOSITORY_CORE_PGO_DIRECTORY:[^=]+=.+$/m.test(read(path.join(tree, 'CMakeCache.txt'))) ||
        /-f(auto-profile|profile-(use|generate|instr-use|instr-generate|sample-use))/.test(read(path.join(tree, 'build.ninja'))))
        throw Error('PGO or experiment graph cannot supply products: ' + tree);
}

function matrix(dir, delivery, outputs) {
    const rows = candidates(dir, 'final');
    for (const tree of new Set(rows.map(row => row.tree))) verifyCompilerPolicy(tree);
    const names = rows.map(row => row.target).sort();
    if (JSON.stringify(names) !== JSON.stringify([...outputs].sort()))
        throw new Error('Receiver set differs from reviewed Git inventory: ' + names);
    if (delivery) refresh(dir, rows);
    return rows;
}

module.exports = { matrix, identity, proofKey, verifyCompilerPolicy };
