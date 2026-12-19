'use strict';

// Enumerate each graph once. An exact names file avoids CTest regex expansion.
const fs = require('node:fs');
const path = require('node:path');
const { Worker, workerData, isMainThread } = require('node:worker_threads');
const { execute, inventory, select } = require('./coverage.js');
const { hash } = require('./publication.js');

function graphs(dir, rows, component, layers) {
    const result = new Map();
    for (const { id, tree } of rows) {
        if (id.endsWith('-common')) result.set(id, { tree, required: ['unit'],
            applies: component ? (_, props) => props.find(p => p.name === 'LABELS').value.includes(component) : undefined });
        else if (id.endsWith('-default')) result.set(id, { tree, required: ['unit', 'integration', 'checks'] });
        else if (id.endsWith('-runos')) result.set(id, { tree, required: ['unit', 'integration', 'checks'],
            applies: name => name.startsWith('runos.') || name.includes('.links/runos') });
        else if (id.startsWith('x64-')) result.set(id, { tree, required: ['integration'],
            applies: name => name.startsWith('integration.') || name.endsWith('.integration/setup') });
    }
    if (layers.length) {
        const { owns } = require('./application.js');
        for (const [id, graph] of result) {
            if (!id.endsWith('-default')) continue;
            graph.required = ['unit', 'integration'];
            graph.applies = (name, properties) => {
                const labels = properties.find(p => p.name === 'LABELS').value;
                return layers.some(layer => labels.includes(layer) ||
                    owns(layer, id.slice(0, 3), name, labels));
            };
        }
    }
    if (!fs.existsSync(path.join(dir, 'packages.txt')) && layers.length) return result;
    if (result.size === 1 && result.has('x64-runos')) return result;
    for (const line of fs.readFileSync(path.join(dir, 'packages.txt'), 'utf8').trim().split(/\r?\n/)) {
        const [id, tree] = line.split('|');
        result.set(id, { tree, required: [], standalone: true });
    }
    return result;
}

// Limit concurrency across disjoint graph roots. A failed lane never
// leaves children writing evidence after the qualification lock is released.
async function pool(queue, slots) {
    async function lane() {
        while (queue.length) {
            const data = queue.shift();
            await new Promise((resolve, reject) => {
                const child = new Worker(__filename, { workerData: data });
                child.once('error', reject);
                child.once('exit', code => code ? reject(new Error('Failed graph: ' + data.id)) : resolve());
            });
        }
    }
    const results = await Promise.allSettled(Array.from({ length: Math.min(slots, queue.length) }, lane));
    for (const result of results) if (result.status === 'rejected') throw result.reason;
}

if (!isMainThread && require.main === module) {
    const { dir, id, tree, ctest, expected } = workerData;
    if (expected) batch(workerData);
    else execute(dir, id + '-list', [ctest, '--test-dir', tree, '--show-only=json-v1'], undefined, 600000);
}

async function discover(dir, rows, build, app, component, layers = []) {
    const { ctest } = require('./cmake.js');
    const plans = new Map();
    const trees = app ? require('./application.js').graphsForApp(rows, app) : graphs(build, rows, component, layers);
    await pool([...trees].map(([id, { tree }]) => ({ dir, id, tree, ctest })),
        Math.min(4, Number(process.env.NXVM_JOBS || 4)));
    for (const [id, { applies, required }] of trees) {
        const plan = inventory(fs.readFileSync(path.join(dir, id + '-list.log')), applies);
        const groups = new Set(plan.values());
        for (const group of required)
            if (!groups.has(group)) throw new Error(id + ' missing ' + group);
        plans.set(id, plan);
    }
    if (app && app !== 'runos') return { plans, trees };
    const common = rows.every(row => row.id.endsWith('-common'));
    const runos = plans.get('x64-runos');
    for (const name of ['runos.guest-sp2', 'runos.guest-native', 'runos.guest-graphics',
        'runos.guest-qualify', 'runos.guest-dos'])
        if (!common && (!layers.length || layers.includes('runos')) && runos?.get(name) !== 'integration') throw new Error('Missing guest: ' + name);
    if (plans.size === 1) return { plans, trees };
    if (component) {
        for (const arch of component === 'x86-core-whp' ? ['x64'] : ['x64', 'x86']) {
            const aggregate = plans.get(arch + '-common');
            for (const [name, group] of plans.get(arch + '-' + component))
                if (aggregate.get(name) !== group) throw Error('Missing component registration: ' + name);
        }
        return { plans, trees };
    }
    if (layers.length) {
        const { apps } = require('./layers.js');
        for (const layer of layers) {
            if (apps.has(layer)) {
                if (!rows.some(row => row.app === layer)) throw Error('Missing App: ' + layer);
                continue;
            }
            for (const arch of layer === 'x86-core-whp' ? ['x64'] : ['x64', 'x86']) {
                const root = plans.get(arch + '-default');
                for (const [name, group] of plans.get(arch + '-' + layer))
                    if (root.get(name) !== group) throw Error('Missing layer registration: ' + name);
            }
        }
        return { plans, trees };
    }
    const roots = common ? ['x86-common', 'x64-common'] :
        ['x86-default', 'x64-default', 'x64-model', 'x64-at', 'x64-xt'];
    for (const id of roots)
        if (!plans.has(id)) throw new Error('Missing profile: ' + id);
    for (const id of roots.filter(id => id.endsWith('-default'))) {
        const plan = plans.get(id);
        for (const name of ['repository.coverage', 'repository.handoff', 'repository.publication', 'repository.impact',
            'lib.integration/native_midi_output', 'lib.integration/kvm_window_modal',
            'mynes.integration/NROM', 'myraidenii.integration/window', 'nxvm.integration/window'])
            if (!plan.has(name)) throw new Error('Missing registration: ' + id + '/' + name);
    }

    for (const [id, { standalone }] of trees) {
        if (!standalone) continue;
        const root = plans.get(id.slice(0, 3) + (common ? '-common' : '-default'));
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
    const { plans, trees } = await discover(dir, state.rows, state.build, state.app, state.component, state.layers);
    const chosen = select(plans, scope.name, scope.names);

    if (scope.name === 'medium' && scope.names.some(name => name.startsWith('runos.'))) {
        for (const [name, group] of plans.get('x64-runos'))
            if (group === 'integration' && !scope.names.includes(name))
                throw new Error('RunOS medium also requires ' + name);
    }
    return { chosen, trees };
}

function batch({ dir, supervisor, id, tree, group, jobs, ctest, expected }) {
    const task = id + '-' + group;
    const file = path.join(dir, task + '.txt');
    fs.writeFileSync(file, expected.join('\n') + '\n');
    const desktop = expected.filter(name => name.endsWith('/desktop')).length;
    const deadline = (id.endsWith('runos') ? 1200 : id.endsWith('model') ? 330 : 300)
        + desktop * 1620 + expected.filter(name => name.startsWith('mynes.integration/')).length * 600;
    execute(dir, task, [supervisor, '--tray=false', '--timeout', deadline + 's', '--', ctest, '--test-dir', tree, '--tests-from-file', file,
        '--parallel', group === 'unit' ? String(jobs) : '1', '--no-tests=error', '--output-on-failure',
        '--output-junit', path.join(dir, task + '.xml')], expected);
}

async function prove(dir, supervisor, { chosen, trees }, jobs = 8, app, layers = []) {
    const { cmake, ctest } = require('./cmake.js');
    fs.writeFileSync(path.join(dir, 'selection.json'), JSON.stringify(chosen));
    const run = (name, seconds, args, expected) => execute(dir, name,
        [supervisor, '--tray=false', '--timeout', seconds + 's', '--', ...args], expected);
    for (const width of ['x64', 'x86']) {
        if (app || layers.length || !trees.has(width + '-default')) continue;
        const { tree } = trees.get(width + '-default');
        const log = run(width + '-checks', 7200, [cmake, '--build', tree, '--parallel', String(jobs),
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
        const independent = [];
        for (const [id, { tree }] of trees) {
            const expected = chosen.filter(row => row.group === group && row.id === id).map(row => row.name);
            if (!expected.length) continue;
            const data = { dir, supervisor, id, tree, group, jobs, ctest, expected };
            if (group === 'unit' && trees.get(id).standalone)
                independent.push({ ...data, jobs: 1 });
            else batch(data);
        }
        // Front-load the two long CPU suites so smaller packages fill
        // remaining slots while V30 instruction sweeps are running.
        independent.sort((a, b) => Number(b.id.endsWith('-x86-core-soft')) -
            Number(a.id.endsWith('-x86-core-soft')));
        await pool(independent, Math.min(4, jobs));
    }
    return { selection: hash(path.join(dir, 'selection.json')), total: chosen.length };
}

module.exports = { prove, validate };
