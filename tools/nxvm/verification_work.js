'use strict';

// Static cost model for the reviewed CTest script families. No CMake commands
// are executed and this inventory cannot replace manifest or source checks.
const fs = require('node:fs');
const path = require('node:path');
const root = path.resolve(__dirname, '../..');

function sources(directory, prefix = '') {
    if (!prefix) {
        const local = path.join(root, directory);
        if (fs.realpathSync(local) !== local) throw new Error('Redirected package ' + directory);
    }
    const names = [];
    for (const item of fs.readdirSync(path.join(root, directory, prefix), { withFileTypes: true })) {
        const name = prefix + item.name;
        if (item.isDirectory()) names.push(...sources(directory, name + '/'));
        else if (item.isFile()) names.push(name);
        else throw new Error('Unexpected entry in ' + directory + '/' + name);
    }
    return names;
}

function packagePath(value) {
    const key = path.relative(root, path.resolve(root, value)).replaceAll('\\', '/');
    if (!/^(src|test)\/(x86-core-base|x86-core-soft|nxvm-hardware|nxvm-machine|nxvm-product)$/.test(key))
        throw new Error('Unreviewed package ' + key);
    return key;
}

// Count explicit CMake data operations, excluding build script parsing,
// metadata lookups and nested include resolution. STRINGS is one pass.
function workload(args, files) {
    const file = args.match(/"-P" "([^"]+)"$/)?.[1];
    if (!file || !path.isAbsolute(file)) throw new Error('Expected absolute script path');
    const script = path.relative(root, file).replaceAll('\\', '/');
    const option = args.match(/"-D(?:TEST_ROOTS?|CORPUS_ROOT|X86_ROOT)=([^"]+)"/);
    const chip = script === 'test/x86-core-soft/machine/verify_boundary.cmake';
    if (chip ? option : !option || !path.isAbsolute(option[1]))
        throw new Error('Unexpected package argument for ' + script);
    const directory = chip ? 'test/x86-core-soft' : packagePath(option[1]);
    const names = files(directory);
    const host = new Set((args.match(/"-DTEST_HOST_SOURCES=([^"]+)"/)?.[1] || '')
        .split(/\\*;/).filter(Boolean));
    for (const name of host) if (!names.includes(name)) throw new Error('Unknown exclusion ' + name);
    const passes = [];
    const add = (name, op) => passes.push([directory + '/' + name, op]);
    const code = names.filter(name => /\.[ch]$/.test(name));
    let walks = 1;
    const checker = script.replace(/^test\/lib\/support\//, 'test/');
    if (checker === 'test/verify_manifest.cmake' ||
        (directory.endsWith('/x86-core-soft') && script === 'src/x86-core-soft/verify_manifest.cmake') ||
        (/^src\/nxvm-(hardware|machine|product)$/.test(directory) && script === directory + '/verify_manifest.cmake')) {
        if (!names.includes('MANIFEST.sha256')) throw new Error('Missing manifest in ' + directory);
        add('MANIFEST.sha256', 'strings');
        for (const name of names) {
            if (name === 'MANIFEST.sha256') continue;
            add(name, 'read');
            add(name, 'hash');
        }
    } else if (checker === 'test/verify_types_boundary.cmake' ||
               checker === 'test/verify_test_boundaries.cmake') {
        for (const name of code) {
            if (!host.has(name) || checker === 'test/verify_types_boundary.cmake') add(name, 'read');
            if (!host.has(name)) add(name, 'strings');
        }
    } else if (script === directory + '/verify_corpus.cmake' &&
               /^src\/(x86-core-soft|nxvm-hardware|nxvm-machine|nxvm-product)$/.test(directory)) {
        walks = 2;
        for (const name of code) add(name, 'read');
        for (const name of names) {
            if (name !== 'verify_corpus.cmake' && /((^|\/)CMakeLists\.txt|\.cmake)$/.test(name))
                add(name, 'read');
        }
    } else if (chip) {
        for (const name of code.filter(n => n.startsWith('machine/'))) {
            add(name, 'strings');
            add(name, 'read');
        }
    } else if (/^test\/x86-core-soft\/cpu\/verify_(address_span|stack_frame|decode_admission|host_arithmetic)\.cmake$/.test(script)) {
        if (directory !== 'src/x86-core-soft' || !names.includes('cpu/cpu_instructions.c'))
            throw new Error('Unexpected CPU input');
        walks = 0;
        add('cpu/cpu_instructions.c', /address_span|stack_frame/.test(script) ? 'strings' : 'read');
    } else throw new Error('Unreviewed script ' + script);
    return { script, directory, walks, passes };
}

module.exports = function inventory(signatures) {
    const listings = new Map();
    function files(directory) {
        if (!listings.has(directory)) listings.set(directory, sources(directory));
        return listings.get(directory);
    }
    const empty = () => ({ launches: 0, walks: 0, read: 0, strings: 0, hash: 0 });
    const observedShape = empty(), perSignature = empty();
    const paths = new Map();
    const groups = signatures.map(({ id, args, observations }) => {
        const { script, directory, walks, passes } = workload(args, files);
        const calls = observations.length;
        const costs = { ...empty(), launches: 1, walks };
        for (const [name, op] of passes) {
            costs[op]++;
            if (!paths.has(name)) paths.set(name, { name, passes: 0, hashes: 0 });
            const item = paths.get(name);
            item.passes += calls;
            if (op === 'hash') item.hashes += calls;
        }
        for (const key of Object.keys(costs)) {
            observedShape[key] += costs[key] * calls;
            perSignature[key] += costs[key];
        }
        return { id, directory, script, calls, costs };
    });
    if (!groups.length) throw new Error('Missing repeated script registrations');
    const inputs = [...paths.values()].sort((a, b) => b.passes - a.passes || a.name.localeCompare(b.name));
    return { diagnosticOnly: true, observedShape, perSignature, distinctRoots: listings.size,
        distinctInputs: inputs.length, distinctHashInputs: inputs.filter(i => i.hashes).length,
        hottest: inputs.slice(0, 10), groups };
};

module.exports.sources = sources;
