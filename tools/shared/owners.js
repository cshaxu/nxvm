'use strict';

const path = require('node:path');
const { apps, backend } = require('./layers.js');
const ab = ['lib', 'kvm', 'emulator', 'host', 'x86-debug', 'ibmpc-product'];
const cd = ['x86-core-base', 'x86-core-soft', 'x86-core-whp', 'ibmpc-hardware', 'ibmpc-machine'];
const packages = [...ab.filter(name => name !== 'host'), ...cd];
const profiles = { xt: 'my5160', at: 'my5170', runos: 'runos' };

function owner(id, name, labels) {
    const key = id.split('.')[0].slice(4);
    if (Object.hasOwn(profiles, key)) return profiles[key];
    if (packages.includes(key)) return key;
    if (name === 'repository.myob300-desktop-data') return 'myob300';
    if (labels.includes('platform')) return 'platform';
    if (name.startsWith('integration.')) return 'nxvm';
    if (labels.includes('nxvm-whp')) return 'nxvm';
    if (labels.includes('host') || labels.includes('exe-nxvm')) return 'host';
    if (labels.includes('repository')) return 'repository';
    const owners = labels.map(l => backend(l) || l).filter(l => apps.has(l) || packages.includes(l));
    if (owners.length !== 1) throw Error('Unassigned or ambiguous test: ' + id + '/' + name);
    return owners[0];
}

// The following source checks read absolute inputs. Their only graph-local
// state is a disposable verifier sandbox. Never fold executable tests.
const scripts = new Set(['repository.windows-receipts', 'repository.shared-boundaries', 'repository.cpu-timing-manifest',
    'mynes.core.snapshot-fields', 'lib.types-layout', 'lib.test-boundaries',
    ...['line-endings', 'component-headers', 'decoder-80186-ledger',
    'decoder-protected-ledger', 'myob300-desktop-data', 'build-cleanup', 'coverage',
    'publication', 'handoff', 'impact', 'application', 'owners'].map(n => 'repository.' + n)]);
// Source-only scripts consume absolute roots. Preserve every argument and
// property except the CTest working directory and these private scratch roots.
const sources = new Set([
    ...[...packages, 'exe-nxvm'].flatMap(p => [p + '.manifest', p + '.test-manifest']),
    'x86-core-base.src-manifest', 'x86-core-soft.source-manifest',
    'lib.linux-build-contract',
    'kvm.test-boundaries', 'kvm.corpus', 'emulator.test-boundaries', 'x86-debug.test-boundaries', 'ibmpc-product.test-boundaries',
    'emulator.corpus', 'x86-debug.corpus', 'ibmpc-product.corpus', 'ibmpc-machine.corpus', 'ibmpc-hardware.corpus', 'x86-core-soft.corpus',
    'x86-core-base.corpus',
    'x86-core-base.src-ownership', 'x86-core-base.test-ownership', 'x86-core-soft.test-ownership',
    'ibmpc-machine.test-ownership',
    'ibmpc-hardware.test-ownership', 'repository.app-test-support-boundary', 'repository.test-route-partition',
    'x86-core-soft.cpu/instructions-boundary',
    'x86-core-soft.machine/chip-boundary'
]);
const scratch = new Map([
    ['repository.headless-run-behavior', ''],
    ['myraidenii.unit.tools.rom-inventory', '/rom-inventory']
]);

function graphScratch(cwd) {
    if (!cwd) return;
    const relative = path.relative(path.resolve(__dirname, '../../build/.ninja'), cwd);
    if (relative.startsWith('..') || path.isAbsolute(relative)) return;
    return path.join(require('./temp.js').current, 'graphs', relative.split(path.sep)[0]).replaceAll('\\', '/');
}

function equivalence({ name, command, properties }, target) {
    const cwd = properties.find(p => p.name === 'WORKING_DIRECTORY')?.value;
    let work;
    if (scratch.has(name)) {
        work = cwd + scratch.get(name);
        if (command.at(-1) !== work) return;
    } else if (!scripts.has(name)) {
        if (!command.includes('-P')) return;
        if (name === 'unit.nxvm-firmware-embedding') work = '-DWORK=' + (graphScratch(cwd) || cwd) + '/test/nxvm-firmware-embedding';
        else if (!sources.has(name)) return;
        if (work && !command.includes(work)) return;
    }
    return JSON.stringify([target, name, command.map(arg => arg === work ? null : arg),
        properties.filter(p => p.name !== 'WORKING_DIRECTORY')]);
}

function lane(target, name) {
    if (target === 'mypc110' && /^mypc110\.integration\/real-firmware-(fdc-reset|resume-boot-handoff|cold-boot-handoff)$/.test(name))
        return '-firmware';
    if (target === 'mynes' && name.startsWith('mynes.integration/')) return '-rom';
    if (target === 'nxvm' && (name.startsWith('integration.app-default-test-integration-') ||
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
        if (!requests.has(task)) requests.set(task, { id, group, task, owner: target, expected: [], covers: [] });
        const request = requests.get(task);
        if (key) proofs.set(key, request);
        request.expected.push(name);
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

module.exports = { independent, partition, owner, packages, profiles, ab, cd };
