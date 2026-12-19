'use strict';

const { apps } = require('./layers.js');
const packages = ['lib', 'emulator', 'x86-debug', 'x86-ibmpc',
    'x86-core-base', 'x86-core-soft', 'x86-core-whp', 'x86-nxvm'];
const profiles = { xt: 'my5160', at: 'my5170', model: 'mydeskpro386', runos: 'runos' };

function owner(id, name, labels) {
    const key = id.slice(4);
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

function purpose(group, name) {
    if (group === 'checks') return 'check';
    if (/-(selftest|negative)$/.test(name)) return 'verifier';
    return group;
}


// These scripts construct disposable probes. They do not consume ABI,
// binaries or preset state. No normalization for product or compiled tests.
const probes = new Set(['lib.types-layout-selftest', 'lib.test-boundaries-selftest',
    'lib.test-types-boundary-selftest']);

function equivalence(test, target) {
    const { name, command, properties } = test;
    if (target !== 'lib' || !probes.has(name) || !command.includes('-P')) return;
    const cwd = properties.find(p => p.name === 'WORKING_DIRECTORY').value;
    const work = '-DTEST_WORK_DIR=' + cwd;
    if (!command.includes(work)) return;
    return JSON.stringify([name, command.filter(arg => arg !== work),
        properties.filter(p => p.name !== 'WORKING_DIRECTORY')]);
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
        const task = id + '-' + target + '-' + group;
        if (!requests.has(task)) requests.set(task, { id, group, task, owner: target, expected: [], covers: [], purposes: {} });
        const request = requests.get(task);
        if (key) proofs.set(key, request);
        request.expected.push(name);
        request.purposes[name] = purpose(group, name);
    }
    return [...requests.values()];
}

module.exports = { partition, owner, purpose };
