'use strict';

const path = require('node:path');
const { hash } = require('./publication.js');
const { apps } = require('./layers.js');
const packages = ['lib', 'emulator', 'x86-debug', 'x86-ibmpc',
    'x86-core-base', 'x86-core-soft', 'x86-core-whp', 'x86-nxvm'];
const profiles = { xt: 'my5160', at: 'my5170', model: 'mydeskpro386', runos: 'runos' };

function owner(id, name, labels) {
    const key = id.split('.')[0].slice(4);
    if (Object.hasOwn(profiles, key)) return profiles[key];
    if (packages.includes(key)) return key;
    if (name === 'repository.myob300-desktop-data') return 'myob300';
    if (name === 'integration.x86-nxvm-board-contract-whp') return 'x86-nxvm';
    if (name.startsWith('integration.')) return 'nxvm';
    if (labels.includes('nxvm-whp')) return 'nxvm';
    if (labels.includes('repository')) return 'repository';
    const owners = labels.map(l => l.replace(/^app-/, '')).filter(l => apps.has(l) || packages.includes(l));
    if (owners.length !== 1) throw Error('Unassigned or ambiguous test: ' + id + '/' + name);
    return owners[0];
}

// Frozen suites generate disposable mutations using only CMake and
// the pinned component inputs. Source checks always remain separate.
const mutations = new Set(['lib.types-layout-selftest', 'lib.test-boundaries-selftest',
    'lib.test-types-boundary-selftest', 'emulator.verifier-negative',
    'x86-debug.corpus-negative', 'x86-ibmpc.corpus-negative']);

function purpose(group, name) {
    if (group === 'checks') return 'check';
    if (name === 'lib.test-registration' || /-(selftest|negative)$/.test(name)) return 'verifier';
    return group;
}


// These scripts construct disposable probes. They do not consume ABI,
// binaries or preset state. No normalization for product or compiled tests.
const probes = new Set(['lib.test-registration', 'lib.types-layout-selftest', 'lib.test-boundaries-selftest',
    'lib.test-types-boundary-selftest']);

// The following source checks read absolute inputs. Their only graph-local
// state is a disposable verifier sandbox. Never fold executable tests.
const checks = new Set(['lib.types-layout', 'lib.test-boundaries',
    ...['line-endings', 'component-headers', 'decoder-80186-ledger',
    'decoder-protected-ledger', 'myob300-desktop-data', 'build-cleanup', 'coverage',
    'publication', 'handoff', 'impact', 'application', 'owners'].map(n => 'repository.' + n)]);
// Source-only scripts consume absolute roots. Preserve every argument and
// property except the CTest working directory and these private scratch roots.
const sources = new Set([
    ...packages.flatMap(p => [p + '.manifest', p + '.test-manifest']),
    'x86-core-base.src-manifest', 'x86-core-soft.source-manifest',
    'lib.linux-build-contract', 'lib.component-dag', 'lib.kvm-naming',
    'emulator.test-boundaries', 'x86-debug.test-boundaries', 'x86-ibmpc.test-boundaries',
    'emulator.corpus', 'x86-debug.corpus', 'x86-ibmpc.corpus', 'x86-nxvm.corpus', 'x86-core-soft.corpus',
    'x86-core-base.src-ownership', 'x86-core-base.test-ownership', 'x86-core-soft.test-ownership',
    'x86-nxvm.test-ownership', 'x86-nxvm.app-test-support-boundary',
    'x86-core-soft.cpu/address-span-boundary', 'x86-core-soft.cpu/decode-admission-boundary',
    'x86-core-soft.cpu/host-arithmetic-boundary', 'x86-core-soft.cpu/stack-frame-boundary',
    'x86-core-soft.machine/chip-boundary'
]);
const workDirs = new Map([
    ['x86-nxvm.cpu-bus-boundary-negative', 'cpu-bus-boundary-negative'],
    ['unit.fdc-boundary-negative', 'fdc-boundary-negative'],
    ['x86-nxvm.test-route-partition-negative', 'route-partition-probe'],
    ['x86-nxvm.dependency-dag-negative', 'dependency-dag-negative']
]);
const probeDirs = new Map([
    ['x86-ibmpc.corpus-negative', 'corpus-negative'],
    ['x86-core-soft.cpu/host-arithmetic-verifier-negative', 'host-arithmetic-negative'],
    ['x86-core-soft.cpu/stack-frame-verifier-negative', 'stack-frame-negative'],
    ['emulator.verifier-negative', 'verifier-probe'],
    ['x86-debug.corpus-negative', 'corpus-negative'],
    ['x86-nxvm.verifier-negative', 'verifier-probe'],
    ['x86-core-soft.verifier-negative', 'verifier-probe']
]);

function equivalence({ name, command, properties }, target) {
    const cwd = properties.find(p => p.name === 'WORKING_DIRECTORY')?.value;
    let work;
    if (!checks.has(name)) {
        if (!command.includes('-P')) return;
        if (target === 'lib' && probes.has(name)) work = '-DTEST_WORK_DIR=' + cwd;
        else if (probeDirs.has(name)) work = '-DPROBE_ROOT=' + cwd + '/' + probeDirs.get(name);
        else if (workDirs.has(name)) work = '-DWORK=' + cwd + '/' + workDirs.get(name);
        else if (!sources.has(name) && name !== target + '.test-types-boundary') return;
        if (work && !command.includes(work)) return;
    }
    return JSON.stringify([target, name, command.filter(arg => arg !== work),
        properties.filter(p => p.name !== 'WORKING_DIRECTORY')]);
}

function lane(target, name) {
    if (target === 'mypc110' && /^mypc110\.integration\/real-firmware-(fdc-reset|resume-boot-handoff|cold-boot-handoff)$/.test(name))
        return '-firmware';
    if (target === 'mynes' && name.startsWith('mynes.integration/')) return '-rom';
    if (target === 'nxvm' && name.startsWith('integration.vm-')) return '-media';
    return '';
}

// Package-local native units use disposable per-case working directories.
// Never normalize PE content, graph-specific arguments or lifecycle tests.
function nativeKey({ name, command, properties }, target, id, group, digests) {
    if (group !== 'unit' || !packages.includes(target) || !name.startsWith(target + '.') ||
        /\.(integration|links|storage)\//.test(name)) return;
    const [exe, arg] = command;
    const file = path.basename(exe);
    if (!file.startsWith(target + '-test-') && !file.startsWith(target + '-suite-')) return;
    if (command.length !== 1 && !(command.length === 2 && arg === name)) return;
    if (properties.some(p => !['WORKING_DIRECTORY', 'LABELS', 'TIMEOUT'].includes(p.name))) return;
    const dir = properties.find(p => p.name === 'WORKING_DIRECTORY')?.value;
    const work = dir && path.relative(path.dirname(exe), dir).replaceAll('\\', '/');
    if (!work?.startsWith('test/' + target + '-test-') || work.split('/').length !== 2) return;
    if (!digests.has(exe)) digests.set(exe, hash(exe));
    return JSON.stringify([target, name, id.split('-')[0], file, digests.get(exe), arg, work,
        properties.filter(p => p.name !== 'WORKING_DIRECTORY')]);
}

function partition(chosen, registrations) {
    const requests = new Map();
    const proofs = new Map();
    const digests = new Map();
    for (const { id, group, name } of chosen) {
        const test = registrations.get(id).get(name);
        const { properties } = test;
        const labels = properties.find(p => p.name === 'LABELS').value;
        const target = owner(id, name, labels);
        const key = equivalence(test, target) ?? nativeKey(test, target, id, group, digests);
        if (key && proofs.has(key)) {
            proofs.get(key).covers.push({ id, name, group });
            continue;
        }
        const task = id + '-' + target + '-' + group + lane(target, name);
        if (!requests.has(task)) requests.set(task, { id, group, task, owner: target, expected: [], covers: [], purposes: {} });
        const request = requests.get(task);
        if (key) proofs.set(key, request);
        request.expected.push(name);
        request.purposes[name] = purpose(group, name);
    }
    return [...requests.values()];
}

module.exports = { partition, owner, purpose, mutations, packages, profiles };
