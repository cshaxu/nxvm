'use strict';

// Enumerate only selected owner directories. An exact names file avoids CTest regex expansion.
const fs = require('node:fs');
const path = require('node:path');
const { Worker, workerData, isMainThread } = require('node:worker_threads');
const { desktop } = require('./desktop.js');
const { execute, executeBatch, inventory, select } = require('./coverage.js');
const { schedule, split } = require('./schedule.js');
const { partition, mutations, owner, packages, profiles } = require('./owners.js');
const { hash } = require('./publication.js');

// These integrations consume native binaries under the App or Board label.
// The remaining product tests use the software variant.
const nativeTests = new Map([
    ['ibmpc-machine.integration/backend_contract_whp', 'x86-core-whp'],
    ['integration.dll-nxvm-test-integration-dos-nxvm-control-lifecycle-whp', 'nxvm'],
    ['integration.dll-nxvm-test-integration-hdd-nxvm-int13-pio-whp', 'nxvm'],
    ['integration.dll-nxvm-test-diagnostic-linear-hardware', 'nxvm'],
    ['nxvm-whp.integration/window', 'nxvm'],
    ['nxvm-whp.integration/dos', 'nxvm'],
    ['myob300.integration/desktop', 'myob300'],
    ['mypc110.integration/desktop', 'mypc110'],
    ['mypc110.integration/service-admission', 'mypc110'],
    ['mypc110.integration/service-resume', 'mypc110'],
    ['mypc110.integration/dstn-cmos-host', 'mypc110'],
    ['mypc110.integration/artifact-firmware-host', 'mypc110']
]);

function graphs(dir, rows, component, layers) {
    const result = new Map();
    for (const { id, tree } of rows) {
        if (id.endsWith('-common')) result.set(id, { tree, required: ['unit'],
            applies: component ? (_, props) => props.find(p => p.name === 'LABELS').value.includes(component) : undefined });
        else if (id.endsWith('-default')) result.set(id, { tree, required: ['unit', 'integration', 'checks'] });
        else if (id.endsWith('-runos')) result.set(id, { tree, required: ['unit', 'integration', 'checks'],
            applies: name => name.startsWith('runos.') || name === 'x86-core-whp.links/dll-runos' || name === 'x86-core-soft.links/dll-runos-test-soft-check' });
        else result.set(id, { tree, required: id.startsWith('x64-') ? ['unit', 'integration'] : ['unit'] });
    }
    const softCheck = path.join(dir, 'soft-check.txt');
    if (fs.existsSync(softCheck)) result.set('x64-runos', {
        tree: fs.readFileSync(softCheck, 'utf8').trim(), required: ['unit', 'integration'],
        applies: name => name === 'runos.soft' || name === 'x86-core-soft.links/dll-runos-test-soft-check'
    });
    const machineUnits = path.join(dir, 'machine-units.txt');
    if (fs.existsSync(machineUnits))
        result.set('x86-default', { tree: fs.readFileSync(machineUnits, 'utf8').trim(), required: ['unit'] });
    if (layers.length) {
        const { owns } = require('./application.js');
        for (const [id, graph] of result) {
            if (!id.endsWith('-default')) continue;
            const variants = rows.filter(row => row.id === id);
            const available = new Set(variants.filter(row => !row.whp).map(row => row.app));
            const selected = layers.filter(k => !require('./layers.js').apps.has(k) || available.has(k));
            if (id === 'x86-default')
                for (const machine of ['my5160', 'my5170'])
                    if (layers.includes(machine)) selected.push(machine);
            if (variants.length) graph.required = ['unit', 'integration'];
            graph.applies = (name, properties) => {
                const labels = properties.find(p => p.name === 'LABELS').value;
                if (labels.includes('host')) return available.has('host');
                const native = nativeTests.get(name);
                if (native === 'x86-core-whp') return layers.includes(native) || layers.includes('ibmpc-machine');
                if (native) return variants.some(row => row.whp && row.app === native);
                if (name === 'x86-core-soft.links/ibmpc-machine-test-runtime-backend-contract-soft' && layers.includes('x86-core-whp')) return true;
                return selected.some(layer => labels.includes(layer) ||
                    owns(layer, id.slice(0, 3), name, labels));
            };
        }
    }
    return result;
}

// Limit concurrency across disjoint graph roots. A failed lane never
// leaves children writing evidence after the qualification lock is released.
async function pool(queue, slots, executeItem) {
    async function lane() {
        while (queue.length) await executeItem(queue.shift());
    }
    const results = await Promise.allSettled(Array.from({ length: Math.min(slots, queue.length) }, lane));
    for (const result of results) if (result.status === 'rejected') throw result.reason;
}

function enumerate(data) {
    return new Promise((resolve, reject) => {
        const child = new Worker(__filename, { workerData: data });
        child.once('error', reject);
        child.once('exit', code => code ? reject(new Error('Failed graph: ' + data.name)) : resolve());
    });
}

if (!isMainThread && require.main === module) {
    const { dir, name, tree, ctest, key, output, cache, manifest } = workerData;
    execute(dir, name, [workerData.launcher, ctest, '--test-dir', tree, '--show-only=json-v1'], undefined, 600000);
    if (!JSON.parse(fs.readFileSync(output)).tests.some(test => !test.command)) {
        fs.copyFileSync(output, cache);
        fs.writeFileSync(manifest, JSON.stringify({ key, sha256: hash(output) }));
    }
}

// CTest includes child registrations. Bind discovery to every generated
// test file, the graph identity and the actual CTest executable.
function discoverTree({ dir, id, scratch, tree, ctest, pcUnitsOnly, files, ctestHash }) {
    const name = id + '-list';
    const start = performance.now();
    const registration = [...new Set([tree, ...(files || [])].map(f => path.resolve(f)))].flatMap(root =>
        fs.readdirSync(root, { recursive: true }).filter(f => f.endsWith('CTestTestfile.cmake')).sort()
            .map(f => [path.join(root, f), hash(path.join(root, f))]));
    const key = JSON.stringify([pcUnitsOnly, ctestHash, tree, registration]);
    const output = path.join(dir, name + '.log');
    const cache = path.join(tree, '.test-list');
    const manifest = cache + '.json';
    if (fs.existsSync(cache) && fs.existsSync(manifest)) {
        const saved = JSON.parse(fs.readFileSync(manifest));
        if (saved.key === key && saved.sha256 === hash(cache)) {
            fs.copyFileSync(cache, output, fs.constants.COPYFILE_EXCL);
            const elapsed = (performance.now() - start) / 1000;
            fs.writeFileSync(path.join(dir, name + '.json'),
                JSON.stringify({ name, elapsed, sha256: saved.sha256, reused: true, rc: 0 }));
            console.log(name, elapsed, 's reused inventory');
            return;
        }
    }
    return require('./workspace.js').batch(dir, { owner: 'discovery', id: scratch, slot: 0, task: name }, work =>
        enumerate({ launcher: desktop(), dir, name, tree: privateRoot(work, 0, tree), ctest, key, output, cache, manifest }));
}

// Choose native CTest directories before launching CTest. The graph ID
// identifies the build, while the inventory ID also identifies the owner.
const { apps } = require('./layers.js');

function receivers(id, app, component, layers, rows) {
    const arch = id.slice(0, 3);
    const profile = id.slice(4);
    if (app) return [app];
    if (component) return [component];
    if (profiles[profile]) return [profiles[profile]];
    const available = packages.filter(p => arch === 'x64' || p !== 'x86-core-whp');
    if (profile === 'common') return available;
    if (!layers.length) {
        const products = new Set(require('./impact.js').receiverFiles()
            .filter(file => file.endsWith(arch === 'x64' ? '64.dll' : '32.dll'))
            .map(require('./impact.js').receiverOwner));
        const units = arch === 'x86' ? [profiles.xt, profiles.at] : [];
        return [...available, 'repository', 'platform', 'host', ...units,
            ...[...products].filter(a => !Object.values(profiles).includes(a))];
    }
    const variants = rows.filter(row => row.id === id);
    const selected = layers.filter(layer => available.includes(layer) ||
        variants.some(v => v.app === layer));
    if (arch === 'x86')
        for (const machine of ['my5160', 'my5170'])
            if (layers.includes(machine)) selected.push(machine);
    if (layers.some(k => k === 'lib' || k === 'kvm' ||
        (arch === 'x64' && (k === 'x86-core-whp' || k === 'ibmpc-machine')))) selected.push('platform');
    if (variants.some(v => v.app === 'host')) selected.push('host');
    if (arch === 'x64' && layers.includes('x86-core-whp'))
        selected.push('x86-core-soft');
    return [...new Set(selected)];
}

function ownerTrees(id, graph, targets, layers = []) {
    const entries = fs.readFileSync(path.join(graph.tree, 'registrations.txt'), 'utf8')
        .trim().split(/\r?\n/).map(line => line.split('|'));
    const result = [];
    for (const receiver of targets) {
        // Only the peer link check needs the software CPU owner in a WHP-only plan.
        const contract = layers.includes('x86-core-whp') && !layers.includes(receiver) &&
            receiver === 'x86-core-soft';
        const leaves = entries.filter(([key, leaf]) => key === receiver &&
            (!contract || leaf === 'owners/' + receiver));
        if (!leaves.length) throw Error('Missing registration directory: ' + id + '/' + receiver);
        const key = profiles[id.slice(4)] ? id : id + '.' + receiver;
        const tree = contract ? path.join(graph.tree, 'owners', receiver) : path.join(graph.tree, '.inventory', receiver);
        const files = leaves.map(([, leaf]) => path.resolve(graph.tree, leaf).replaceAll('\\', '/'));
        result.push([key, { id, tree, scratch: contract ? key + '-contract' : key, root: graph.tree, receiver, files,
            count: leaves.reduce((n, row) => n + Number(row[2]), 0) }]);
    }
    return result;
}

async function discover(dir, rows, build, app, component, layers = [], pcUnitsOnly = false) {
    const { ctest } = require('./cmake.js');
    const plans = new Map();
    const registrations = new Map();
    const graphsById = app ? require('./application.js').graphsForApp(rows, app) : graphs(build, rows, component, layers);
    const trees = new Map();
    for (const [id, graph] of graphsById) {
        const targets = receivers(id, app, component, layers, rows);
        for (const [key, tree] of ownerTrees(id, graph, targets, layers)) trees.set(key, tree);
    }
    const ctestHash = hash(ctest);
    const queue = [...trees].map(([id, { tree, files, scratch }]) => ({ dir, id, scratch, tree, files, ctest, pcUnitsOnly, ctestHash }));
    await pool(queue, Math.min(4, Number(process.env.NXVM_JOBS || 4)), discoverTree);
    const groups = new Map();
    const scratch = path.join(require('./temp.js').current, 'graphs');
    const directories = new Set();
    for (const [key, { id, count, receiver }] of trees) {
        const { applies, tree } = graphsById.get(id);
        const base = path.join(scratch, path.basename(tree));
        directories.add(path.join(base, 'results'));
        directories.add(path.join(base, 'x86-core-soft', 'results'));
        const source = JSON.parse(fs.readFileSync(path.join(dir, key + '-list.log')));
        const { tests } = source;
        if (count !== undefined && tests.length !== count) throw Error('Registration count changed: ' + key);
        const selected = new Map();
        for (const test of tests) {
            const labels = test.properties.find(p => p.name === 'LABELS').value;
            if (owner(id, test.name, labels) !== receiver || selected.has(test.name))
                throw Error('Wrong owner or duplicate: ' + key + '/' + test.name);
            const cwd = test.properties.find(p => p.name === 'WORKING_DIRECTORY')?.value;
            if (cwd && path.resolve(cwd).startsWith(base + path.sep)) directories.add(cwd);
            selected.set(test.name, test);
        }
        registrations.set(key, selected);
        if (applies && !tests.some(t => applies(t.name, t.properties))) continue;
        const plan = inventory(source, applies, pcUnitsOnly && !id.endsWith('-runos') && !id.endsWith('-common'));
        if (!groups.has(id)) groups.set(id, new Set());
        for (const group of plan.values()) groups.get(id).add(group);
        plans.set(key, plan);
    }
    for (const [id, graph] of graphsById)
        for (const group of graph.required)
            if (!groups.get(id)?.has(group)) throw Error(id + ' missing ' + group);
    for (const output of directories) fs.mkdirSync(output, { recursive: true });
    if (app && app !== 'runos') return { plans, trees, registrations };
    const common = rows.every(row => row.id.endsWith('-common'));
    const runos = plans.get('x64-runos');
    for (const name of ['runos.guest-sp2', 'runos.guest-native', 'runos.guest-graphics',
        'runos.guest-qualify', 'runos.guest-dos'])
        if (!common && (!layers.length || rows.some(row => row.app === 'runos')) && runos?.get(name) !== 'integration') throw new Error('Missing guest: ' + name);
    if (app || graphsById.size === 1) return { plans, trees, registrations };
    for (const layer of component ? [component] : layers.length ? layers : packages) {
        if (apps.has(layer) || layer === 'host') {
            if (!rows.some(row => row.app === layer) && !(layer === 'runos' && plans.has('x64-runos')))
                throw Error('Missing App: ' + layer);
            continue;
        }
        for (const width of layer === 'x86-core-whp' ? ['x64'] : ['x64', 'x86']) {
            if (!plans.has(width + (common ? '-common.' : '-default.') + layer))
                throw Error('Missing embedded ' + width + '-' + layer);
        }
    }
    if (!common && !layers.length) {
        for (const width of ['x64', 'x86']) {
            for (const [owner, cases] of [
                ['host', ['loader']],
                ['lib', ['native_midi_output', 'console_broker_display']],
                ['kvm', ['console_broker_display', 'kvm_frontend', 'kvm_window_modal', 'kvm_window_retirement']],
                ['ibmpc-machine', width === 'x64' ? ['backend_contract_whp'] : []],
                ['x86-core-whp', width === 'x64' ?
                    ['layers', 'executor', 'machine', 'management', 'deadline', 'mapping', 'poll', 'cleanup'] : []]
            ]) {
                const key = width + '-default.' + (owner === 'host' ? owner : 'platform');
                for (const probe of cases)
                    if (plans.get(key)?.get(owner + '.integration/' + probe) !== 'integration')
                        throw Error('Missing integration: ' + key + '/' + probe);
            }
        }
        for (const key of ['x64-at', 'x64-xt'])
            if (!plans.has(key)) throw Error('Missing profile: ' + key);
        for (const width of ['x64', 'x86']) {
            for (const name of ['host.config', 'host.presentation', 'repository.coverage', 'repository.handoff', 'repository.publication', 'repository.impact',
                'mynes.integration/NROM', 'myraidenii.integration/window', 'nxvm.integration/window']) {
                const key = width + '-default.' + name.split('.')[0];
                if (!plans.get(key)?.has(name)) throw Error('Missing registration: ' + key + '/' + name);
            }
        }
    }
    return { plans, trees, registrations };
}

async function validate(dir, state, scope) {
    const { plans, trees, registrations } = await discover(dir, state.rows, state.build, state.app, state.component, state.layers, state.pcUnitsOnly);
    const chosen = select(plans, scope.name);
    if (scope.name === 'l1' || scope.name === 'l2') {
        const covered = new Set(chosen.map(row => trees.get(row.id).receiver));
        for (const target of state.layers)
            if (!covered.has(target)) throw Error('Missing ' + scope.name + ' for ' + target);
    }
    const isolated = !!state.app || (state.layers?.length === 1 && apps.has(state.layers[0]));
    const requests = split(partition(chosen, registrations), registrations, isolated);
    return { chosen, trees, registrations, requests };
}

function privateRoot(dir, slot, tree) {
    // Let CTest create Testing/ in a private root. subdirs retains the
    // original graph's generated commands, properties and working directories.
    // The scheduler leases this slot until the supervisor has closed.
    const root = path.join(dir, 'slot-' + slot + '.ctest');
    const graph = path.resolve(tree).replaceAll('\\', '/');
    fs.mkdirSync(root, { recursive: true });
    const input = path.join(root, 'CTestTestfile.cmake');
    const content = 'subdirs([[' + graph + ']])\n';
    if (!fs.existsSync(input)) fs.writeFileSync(input, content, { flag: 'wx' });
    else if (fs.readFileSync(input, 'utf8') !== content) {
        if (fs.existsSync(path.join(dir, '.lease'))) throw Error('Unexpected CTest input: ' + input);
        fs.writeFileSync(input, content);
    }
    return root;
}

function batch(work, { dir, supervisor, id, tree, jobs, ctest, expected, task, slot }, registrations, graph) {
    const root = privateRoot(work, slot, tree);
    const env = { ...process.env, NXVM_DESKTOP_LAUNCHER: desktop(), NXVM_TEST_OUTPUT: work, TMP: work, TEMP: work, TMPDIR: work };
    if (expected.includes('repository.automation')) {
        env.NXVM_AUTOMATION_COMMANDS = path.join(dir, id + '-automation.txt');
        const commands = [...registrations].filter(([key]) => key.startsWith(graph.id + '.'))
            .flatMap(([, tests]) => [...tests.values()].flatMap(test => test.command));
        fs.writeFileSync(env.NXVM_AUTOMATION_COMMANDS, [path.resolve(graph.root).replaceAll('\\', '/'), ...commands].join('\n'), { flag: 'wx' });
    }
    const file = path.join(dir, task + '.txt');
    fs.writeFileSync(file, expected.join('\n') + '\n');
    const desktopCases = expected.filter(name => name.endsWith('/desktop')).length;
    const deadline = (id.endsWith('runos') ? 1200 : 300)
        + desktopCases * 1620 + expected.filter(name => name.startsWith('mynes.integration/')).length * 600;
    return executeBatch(dir, task, [supervisor, '--tray=false', '--timeout', deadline + 's', '--', desktop(), ctest, '--test-dir', root, '--tests-from-file', file,
        '--parallel', String(jobs), '--no-tests=error', '--output-on-failure',
        '--output-junit', path.join(dir, task + '.xml')], expected, env);
}

// Carry only self-contained mutation checks. Production source checks
// and every native binary still execute. The verified push binds the
// original receipt, even when intervening deliveries were App-only.
function verifierProofs(dir, requests, session, recovery) {
    const { completed } = require('./recovery.js');
    const temp = require('./temp.js');
    const { ledger } = session;
    const rows = requests.filter(r => r.expected.length === 1 && mutations.has(r.expected[0]));
    if (!rows.length) return;
    const key = recovery.probes + ':' + ledger.system;
    const prior = recovery.reuse && require('./baseline.js').selectBase(undefined, key);
    const tasks = {};
    for (const row of rows) {
        const old = prior?.tasks?.[row.task];
        const current = ledger.tasks[row.task];
        if (!current.from && old?.input === current.input &&
            completed(temp.evidence(path.join(temp.root, old.run)), row, old)) {
            current.from = old.run;
            tasks[row.task] = old;
        }
    }
    const reused = Object.keys(tasks);
    console.log('Verifier history', reused.length, '/', rows.length,
        recovery.reuse ? 'matched intact proofs' : 'fresh requested');
    return () => {
        for (const { task } of rows) {
            const { input, receipt } = ledger.tasks[task];
            if (receipt) tasks[task] = { run: path.basename(dir), input, receipt };
        }
        return { key, tasks, reused };
    };
}

async function prove(dir, supervisor, { chosen, trees, requests, registrations }, jobs = 4, app, layers = [], recovery) {
    const { cmake, ctest } = require('./cmake.js');
    fs.writeFileSync(path.join(dir, 'selection.json'), JSON.stringify(chosen));
    fs.writeFileSync(path.join(dir, 'owners.json'), JSON.stringify(requests));
    const widths = ['x64', 'x86'].filter(width =>
        !app && !layers.length && chosen.some(row => row.id === width + '-default.repository'));
    const { measure, save } = require('./report.js').report(dir, requests, widths);
    let session;
    try {
        const lanes = Math.min(jobs, widths.length);
        await pool(widths.map((width, i) => ({ width, i })), lanes, async ({ width, i }) => {
            const { root: tree } = trees.get(width + '-default.repository');
            const budget = String(Math.floor((jobs + lanes - 1 - i) / lanes));
            const request = { owner: 'repository', id: width + '-specialized', slot: 0, task: width + '-checks' };
            await measure(request.task, () => require('./workspace.js').batch(dir, request, async work => {
                const log = await executeBatch(dir, width + '-checks',
                    [supervisor, '--tray=false', '--timeout', '7200s', '--', desktop(), cmake, '--build', tree,
                        '--parallel', budget, '--target', 'verify-current-specialized-gates'],
                    undefined, { ...process.env, NXVM_JOBS: budget, NXVM_TEST_OUTPUT: work, TMP: work, TEMP: work, TMPDIR: work });
                for (const marker of [/Strict CPU smoke command audit passed: 44 target-local compile commands/,
                    /Direct-compilation matrix passed: [1-9]\d* rows, \d+ retained strict, \d+ deferred/,
                    /Verified [1-9]\d* code and script files, 29 scalar probes/])
                    if (!marker.test(log)) throw new Error('Missing audit marker: ' + marker);
            }));
        });
        session = recovery && require('./recovery.js').session(dir, recovery.source,
            recovery.publication, requests, registrations, jobs, [supervisor, desktop(), ctest, cmake, process.execPath], recovery.leaves);
        const proofs = recovery?.probes && verifierProofs(dir, requests, session, recovery);
        const work = session ? requests.filter(r => session.needs(r)) : requests;
        await schedule(work, jobs, request => measure(request.task, async () => {
            const { tree, scratch } = trees.get(request.id);
            const row = session ? session.retry(request) : request;
            try {
                await require('./workspace.js').batch(dir, { ...request, id: scratch }, work =>
                    batch(work, { ...row, dir, supervisor, tree, ctest }, registrations, trees.get(request.id)));
            } catch (error) {
                session?.failed(request);
                throw error;
            }
            session?.done(request);
        }));
        return { selection: hash(path.join(dir, 'selection.json')), total: chosen.length, verifiers: proofs?.() };
    } finally {
        session?.save();
        save(session);
    }
}

module.exports = { prove, validate, privateRoot, discoverTree, verifierProofs, receivers, ownerTrees };
