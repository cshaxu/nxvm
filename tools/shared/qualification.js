'use strict';

// Enumerate each graph once. An exact names file avoids CTest regex expansion.
const fs = require('node:fs');
const path = require('node:path');
const { Worker, workerData, isMainThread } = require('node:worker_threads');
const { execute, inventory, select } = require('./coverage.js');
const { hash } = require('./publication.js');

function graphs(dir, rows) {
    const result = new Map();
    for (const { id, tree } of rows) {
        if (id.endsWith('-default')) result.set(id, { tree, required: ['unit', 'integration', 'checks'] });
        else if (id.endsWith('-runos')) result.set(id, { tree, required: ['unit', 'integration', 'checks'],
            applies: name => name.startsWith('runos.') || name.includes('.links/runos') });
        else if (id.startsWith('x64-')) result.set(id, { tree, required: ['integration'],
            applies: name => name.startsWith('integration.') || name.endsWith('.integration/setup') });
    }
    if (result.size === 1 && result.has('x64-runos')) return result;
    for (const line of fs.readFileSync(path.join(dir, 'packages.txt'), 'utf8').trim().split(/\r?\n/)) {
        const [id, tree] = line.split('|');
        result.set(id, { tree, required: [], standalone: true });
    }
    return result;
}

// Discovery only reads registrations. Limit parallelism across independent
// trees and drain every worker even when one plan fails.
if (!isMainThread && require.main === module) {
    const { dir, id, tree, ctest } = workerData;
    execute(dir, id + '-list', [ctest, '--test-dir', tree, '--show-only=json-v1'], undefined, 600000);
}

async function discover(dir, rows, build) {
    const { ctest } = require('./cmake.js');
    const plans = new Map();
    const trees = graphs(build, rows);
    const queue = [...trees];
    async function worker() {
        while (queue.length) {
            const [id, { tree }] = queue.shift();
            await new Promise((resolve, reject) => {
                const child = new Worker(__filename, { workerData: { dir, id, tree, ctest } });
                child.once('error', reject);
                child.once('exit', code => code ? reject(new Error('Discovery failed: ' + id)) : resolve());
            });
        }
    }
    const results = await Promise.allSettled(Array.from({ length: 4 }, worker));
    for (const result of results) if (result.status === 'rejected') throw result.reason;
    for (const [id, { applies, required }] of trees) {
        const plan = inventory(fs.readFileSync(path.join(dir, id + '-list.log')), applies);
        const groups = new Set(plan.values());
        for (const group of required)
            if (!groups.has(group)) throw new Error(id + ' missing ' + group);
        plans.set(id, plan);
    }
    const runos = plans.get('x64-runos');
    for (const name of ['runos.guest-sp2', 'runos.guest-native', 'runos.guest-graphics',
        'runos.guest-qualify', 'runos.guest-dos'])
        if (runos?.get(name) !== 'integration') throw new Error('Missing guest: ' + name);
    if (plans.size === 1) return { plans, trees };
    for (const id of ['x86-default', 'x64-default', 'x64-model', 'x64-at', 'x64-xt'])
        if (!plans.has(id)) throw new Error('Missing profile: ' + id);
    for (const id of ['x86-default', 'x64-default']) {
        const plan = plans.get(id);
        for (const name of ['repository.coverage', 'repository.handoff', 'repository.publication', 'repository.impact',
            'lib.integration/native_midi_output', 'lib.integration/kvm_window_modal',
            'mynes.integration/NROM', 'myraidenii.integration/window', 'nxvm.integration/window'])
            if (!plan.has(name)) throw new Error('Missing registration: ' + id + '/' + name);
    }

    for (const [id, { standalone }] of trees) {
        if (!standalone) continue;
        const root = plans.get(id.slice(0, 3) + '-default');
        for (const [name, group] of plans.get(id))
            if (root.get(name) !== group) throw new Error('Missing aggregate registration: ' + id + '/' + name);
    }
    for (const width of ['x64', 'x86']) {
        for (const pkg of ['lib', 'emulator', 'x86-debug', 'x86-ibmpc', 'x86-nxvm',
            'x86-core-base', 'x86-core-soft', ...(width === 'x64' ? ['x86-core-whp'] : [])])
            if (!plans.has(width + '-' + pkg)) throw new Error('Missing standalone ' + width + '-' + pkg);
    }
    return { plans, trees };
}

async function validate(dir, state, scope) {
    const { plans, trees } = await discover(dir, state.rows, state.build);
    const chosen = select(plans, scope.name, scope.names);

    if (scope.name === 'medium' && scope.names.some(name => name.startsWith('runos.'))) {
        for (const [name, group] of plans.get('x64-runos'))
            if (group === 'integration' && !scope.names.includes(name))
                throw new Error('RunOS medium also requires ' + name);
    }
    return { chosen, trees };
}

function prove(dir, supervisor, { chosen, trees }) {
    const { cmake, ctest } = require('./cmake.js');
    fs.writeFileSync(path.join(dir, 'selection.json'), JSON.stringify(chosen));
    const run = (name, seconds, args, expected) => execute(dir, name,
        [supervisor, '--tray=false', '--timeout', seconds + 's', '--', ...args], expected);
    for (const width of ['x64', 'x86']) {
        if (!trees.has(width + '-default')) continue;
        const { tree } = trees.get(width + '-default');
        const log = run(width + '-checks', 7200, [cmake, '--build', tree, '--parallel', '8',
            '--target', 'verify-current-specialized-gates']);
        for (const marker of [/Strict CPU smoke command audit passed: 44 target-local compile commands/,
            /Direct-compilation matrix passed: [1-9]\d* rows, \d+ retained strict, \d+ deferred/,
            /Verified [1-9]\d* code and script files, 29 scalar probes/])
            if (!marker.test(log)) throw new Error('Missing audit marker: ' + marker);
    }
    if (trees.has('x64-model')) {
        for (const probe of ['vm-model40-byob-retirement-capture', 'vm-model40-byob-dos-boot-probe'])
            run(probe, 300, [path.join(trees.get('x64-model').tree, probe + '.exe'), '--self-test']);
    }
    for (const group of ['checks', 'unit', 'integration']) {
        for (const [id, { tree }] of trees) {
            const expected = chosen.filter(row => row.group === group && row.id === id).map(row => row.name);
            if (!expected.length) continue;
            const task = id + '-' + group;
            const file = path.join(dir, task + '.txt');
            fs.writeFileSync(file, expected.join('\n') + '\n');
            const desktop = expected.filter(name => name.endsWith('/desktop')).length;
            const deadline = (id.endsWith('runos') ? 1200 : id.endsWith('model') ? 330 : 300)
                + desktop * 1620 + expected.filter(name => name.startsWith('mynes.integration/')).length * 600;
            run(task, deadline, [ctest, '--test-dir', tree, '--tests-from-file', file,
                '--parallel', group === 'unit' ? '8' : '1', '--no-tests=error', '--output-on-failure',
                '--output-junit', path.join(dir, task + '.xml')], expected);
        }
    }
    return { selection: hash(path.join(dir, 'selection.json')), total: chosen.length };
}

module.exports = { prove, validate };
