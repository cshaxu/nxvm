'use strict';

const fs = require('node:fs');
const path = require('node:path');
const { hash } = require('./publication.js');
const { apps, backend } = require('./layers.js');
const packages = ['lib', 'kvm', 'emulator', 'x86-debug', 'ibmpc-product',
    'x86-core-base', 'x86-core-soft', 'x86-core-whp', 'ibmpc-hardware', 'ibmpc-machine'];
const profiles = { xt: 'my5160', at: 'my5170', runos: 'runos' };

function owner(id, name, labels) {
    const key = id.split('.')[0].slice(4);
    if (Object.hasOwn(profiles, key)) return profiles[key];
    if (packages.includes(key)) return key;
    if (name === 'repository.myob300-desktop-data') return 'myob300';
    if (labels.includes('platform')) return 'platform';
    if (name.startsWith('integration.')) return 'nxvm';
    if (labels.includes('nxvm-whp')) return 'nxvm';
    if (labels.includes('host')) return 'host';
    if (labels.includes('repository')) return 'repository';
    const owners = labels.map(l => l.startsWith('dll-') ? backend(l.slice(4)) : l).filter(l => apps.has(l) || packages.includes(l));
    if (owners.length !== 1) throw Error('Unassigned or ambiguous test: ' + id + '/' + name);
    return owners[0];
}

// Frozen suites generate disposable mutations using only CMake and
// the pinned component inputs. Source checks always remain separate.
const mutations = new Set(['lib.types-layout-selftest', 'lib.test-boundaries-selftest',
    'lib.test-types-boundary-selftest', 'emulator.verifier-negative',
    'x86-debug.corpus-negative', 'ibmpc-product.corpus-negative']);

function purpose(group, name) {
    if (group === 'checks') return 'check';
    if (name === 'lib.test-registration' || /-(selftest|negative)$/.test(name)) return 'verifier';
    return group;
}


// These scripts construct disposable probes. They do not consume ABI,
// binaries or preset state. No normalization for product or compiled tests.
const probes = new Set(['lib.test-registration', 'lib.types-layout-selftest', 'lib.test-boundaries-selftest',
    'lib.test-types-boundary-selftest', 'kvm.corpus-selftest', 'kvm.test-boundaries-selftest']);

// The following source checks read absolute inputs. Their only graph-local
// state is a disposable verifier sandbox. Never fold executable tests.
const checks = new Set(['repository.windows-receipts', 'repository.registration-formats',
    'mynes.core.snapshot-fields', 'lib.types-layout', 'lib.test-boundaries',
    ...['line-endings', 'component-headers', 'decoder-80186-ledger',
    'decoder-protected-ledger', 'myob300-desktop-data', 'build-cleanup', 'coverage',
    'publication', 'handoff', 'impact', 'application', 'owners'].map(n => 'repository.' + n)]);
// Source-only scripts consume absolute roots. Preserve every argument and
// property except the CTest working directory and these private scratch roots.
const sources = new Set([
    ...packages.flatMap(p => [p + '.manifest', p + '.test-manifest']),
    'x86-core-base.src-manifest', 'x86-core-soft.source-manifest',
    'lib.linux-build-contract', 'lib.component-dag', 'kvm.naming',
    'kvm.test-boundaries', 'kvm.corpus', 'emulator.test-boundaries', 'x86-debug.test-boundaries', 'ibmpc-product.test-boundaries',
    'emulator.corpus', 'x86-debug.corpus', 'ibmpc-product.corpus', 'ibmpc-machine.corpus', 'ibmpc-hardware.corpus', 'x86-core-soft.corpus',
    'x86-core-base.corpus', 'x86-core-base.corpus-negative',
    'x86-core-base.src-ownership', 'x86-core-base.test-ownership', 'x86-core-soft.test-ownership',
    'ibmpc-machine.test-ownership',
    'ibmpc-hardware.test-ownership', 'ibmpc-hardware.app-test-support-boundary',
    'x86-core-soft.cpu/address-span-boundary', 'x86-core-soft.cpu/decode-admission-boundary',
    'x86-core-soft.cpu/host-arithmetic-boundary', 'x86-core-soft.cpu/stack-frame-boundary',
    'x86-core-soft.machine/chip-boundary'
]);
const scratch = new Map([
    ['repository.cpu-timing-manifest', ''],
    ['repository.headless-run-behavior', ''],
    ['myraidenii.unit.tools.rom-inventory', '/rom-inventory']
]);

const fixtureDirs = new Map([
    ['lib.component-dag-forbidden-include', 'dag'],
    ['lib.component-dag-relative-include', 'relative'],
    ['lib.component-dag-unknown-include', 'unknown'],
    ['lib.component-control-ownership', 'control'],
    ['kvm.naming-forbidden', 'naming']
]);

const workDirs = new Map([
    ['unit.nxvm-firmware-embedding', 'test/nxvm-firmware-embedding'],
    ['ibmpc-hardware.cpu-bus-boundary-negative', 'cpu-bus-boundary-negative'],
    ['unit.fdc-boundary-negative', 'fdc-boundary-negative'],
    ['ibmpc-hardware.test-route-partition-negative', 'route-partition-probe'],
    ['ibmpc-hardware.dependency-dag-negative', 'dependency-dag-negative']
]);
const probeDirs = new Map([
    ['ibmpc-product.corpus-negative', 'corpus-negative'],
    ['x86-core-soft.cpu/host-arithmetic-verifier-negative', 'host-arithmetic-negative'],
    ['x86-core-soft.cpu/stack-frame-verifier-negative', 'stack-frame-negative'],
    ['emulator.verifier-negative', 'verifier-probe'],
    ['x86-debug.corpus-negative', 'corpus-negative'],
    ['ibmpc-hardware.verifier-negative', 'verifier-probe'],
    ['x86-core-soft.verifier-negative', 'verifier-probe']
]);

function graphScratch(cwd) {
    if (!cwd) return;
    const relative = path.relative(path.resolve(__dirname, '../../build/.ninja'), cwd);
    if (relative.startsWith('..') || path.isAbsolute(relative)) return;
    return path.join(require('./temp.js').current, 'graphs', relative.split(path.sep)[0]).replaceAll('\\', '/');
}

function equivalence({ name, command, properties }, target) {
    const cwd = properties.find(p => p.name === 'WORKING_DIRECTORY')?.value;
    const graph = graphScratch(cwd);
    const base = graph ? graph + '/' + target : cwd;
    let work;
    let fixture;
    if (scratch.has(name)) {
        work = cwd + scratch.get(name);
        if (command.at(-1) !== work) return;
    } else if (fixtureDirs.has(name)) {
        // Generated negative inputs are only equivalent with the same
        // complete relative file set and bytes. Never erase a runner path.
        const root = base + '/fixtures/' + fixtureDirs.get(name);
        const option = name === 'kvm.naming-forbidden' ? '-DKVM_NAMING_ROOT=' : '-DLIBRARY_ROOT:PATH=';
        work = option + root;
        if (!command.includes(work)) return;
        if (graph && !fs.existsSync(root)) fixture = fixtureDirs.get(name);
        else fixture = fs.readdirSync(root, { recursive: true, withFileTypes: true })
            .map(entry => {
                const file = path.join(entry.parentPath, entry.name);
                return [path.relative(root, file), entry.isDirectory() ? null : hash(file)];
            }).sort();
    } else if (!checks.has(name)) {
        if (!command.includes('-P')) return;
        if (probes.has(name) && name.startsWith(target + '.')) work = '-DTEST_WORK_DIR=' + base;
        else if (probeDirs.has(name)) {
            work = '-DPROBE_ROOT=' + base + '/' + probeDirs.get(name);
        } else if (workDirs.has(name)) work = '-DWORK=' + (graph || cwd) + '/' + workDirs.get(name);
        else if (!sources.has(name) && name !== target + '.test-types-boundary') return;
        if (work && !command.includes(work)) return;
    }
    return JSON.stringify([target, name, fixture, command.map(arg => arg === work ? null : arg),
        properties.filter(p => p.name !== 'WORKING_DIRECTORY')]);
}

function lane(target, name) {
    if (target === 'mypc110' && /^mypc110\.integration\/real-firmware-(fdc-reset|resume-boot-handoff|cold-boot-handoff)$/.test(name))
        return '-firmware';
    if (target === 'mynes' && name.startsWith('mynes.integration/')) return '-rom';
    if (target === 'nxvm' && (name.startsWith('integration.dll-nxvm-test-integration-') ||
        name.startsWith('integration.vm-profile-floppy-boot-matrix.'))) return '-media';
    return '';
}

function partition(chosen, registrations) {
    const requests = new Map();
    const proofs = new Map();
    for (const { id, group, name } of chosen) {
        const test = registrations.get(id).get(name);
        const { properties } = test;
        const labels = properties.find(p => p.name === 'LABELS').value;
        const target = owner(id, name, labels);
        const key = equivalence(test, target);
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

function independent(row, tests) {
    // Multi-case integrations are short probes or linked fixtures. The
    // property and lease checks below exclude linked and shared work.
    return (row.group === 'unit' || row.group === 'integration') && row.expected.length > 1 && !row.locks?.length &&
        row.expected.every(name => !tests.get(name).properties.some(p =>
            /^(DEPENDS|FIXTURES_|RESOURCE_|PROCESSORS|RUN_SERIAL)/.test(p.name)));
}

module.exports = { independent, partition, owner, purpose, mutations, packages, profiles };
