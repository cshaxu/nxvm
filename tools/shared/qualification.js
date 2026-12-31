'use strict';

// Enumerate only selected owner directories. An exact names file avoids CTest regex expansion.
const fs = require('node:fs');
const path = require('node:path');
const { desktop } = require('./desktop.js');
const { captureInventory, executeBatch, inventory, select, sha } = require('./coverage.js');
const { schedule, split } = require('./schedule.js');
const { partition, owner, packages, profiles } = require('./owners.js');
const { hash } = require('./publication.js');

// These integrations consume native binaries under the App or Board label.
// The remaining product tests use the software variant.
const nativeTests = new Map([
    ['ibmpc-machine.integration/backend_contract_whp', 'x86-core-whp'],
    ['integration.app-default-test-integration-dos-nxvm-control-lifecycle-whp', 'nxvm'],
    ['integration.app-default-test-integration-hdd-nxvm-int13-pio-whp', 'nxvm'],
    ['integration.app-default-test-diagnostic-linear-hardware', 'nxvm'],
    ['nxvm-whp.integration/window', 'nxvm'],
    ['nxvm-whp.integration/dos', 'nxvm'],
    ['myob300.integration/desktop', 'myob300'],
    ['mypc110.integration/desktop', 'mypc110'],
    ['mypc110.integration/service-admission', 'mypc110'],
    ['mypc110.integration/service-resume', 'mypc110'],
    ['mypc110.integration/dstn-cmos-host', 'mypc110'],
    ['mypc110.integration/artifact-firmware-host', 'mypc110']
]);

function graphs(dir, rows, layers) {
    const result = new Map();
    for (const { id, tree } of rows) {
        if (id.endsWith('-common')) result.set(id, { tree, required: ['unit'] });
        else if (id.endsWith('-default')) result.set(id, { tree, required: ['unit', 'integration', 'gate'] });
        else if (id.endsWith('-runos')) result.set(id, { tree, required: ['unit', 'integration', 'gate'],
            applies: name => name.startsWith('runos.') || name === 'x86-core-whp.links/app-runos' || name === 'x86-core-soft.links/app-runos-test-soft-check' });
        else result.set(id, { tree, required: id.startsWith('x64-') ? ['unit', 'integration'] : ['unit'] });
    }
    const softCheck = path.join(dir, 'soft-check.txt');
    if (fs.existsSync(softCheck)) result.set('x64-runos', {
        tree: fs.readFileSync(softCheck, 'utf8').trim(), required: ['unit', 'integration'],
        applies: name => name === 'runos.soft' || name === 'x86-core-soft.links/app-runos-test-soft-check'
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
                if (labels.includes('host') || labels.includes('exe-nxvm')) return available.has('host');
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

// CTest includes child registrations. Bind discovery to every generated
// test file, the graph identity and the actual CTest executable.
async function discoverTree({ dir, id, scratch, tree, ctest, pcUnitsOnly, files }) {
    const name = id + '-list';
    const start = performance.now();
    // An inventory can point at a parent and its nested leaves. Include
    // every generated registration exactly once, even after file additions.
    const roots = [];
    const registration = [];
    for (const root of [tree, ...(files || [])].map(f => path.resolve(f)).sort()) {
        if (roots.some(parent => root === parent || root.startsWith(parent + path.sep))) continue;
        roots.push(root);
        for (const file of fs.readdirSync(root, { recursive: true }).filter(f => f.endsWith('CTestTestfile.cmake')).sort()) {
            const input = path.join(root, file);
            registration.push([input, hash(input)]);
        }
    }
    const key = JSON.stringify([pcUnitsOnly, ctest, tree, registration]);
    const output = path.join(dir, name + '.log');
    const cache = path.join(tree, '.test-list');
    const manifest = cache + '.json';
    if (fs.existsSync(cache) && fs.existsSync(manifest)) {
        const saved = JSON.parse(fs.readFileSync(manifest));
        const bytes = saved.key === key && fs.readFileSync(cache);
        if (bytes && saved.sha256 === sha(bytes)) {
            fs.writeFileSync(output, bytes, { flag: 'wx' });
            const elapsed = (performance.now() - start) / 1000;
            fs.writeFileSync(path.join(dir, name + '.json'),
                JSON.stringify({ name, elapsed, sha256: saved.sha256, reused: true, rc: 0 }));
            console.log(name, elapsed, 's reused inventory');
            return JSON.parse(bytes);
        }
    }
    let source;
    await require('./workspace.js').batch(dir, { owner: 'discovery', id: scratch, slot: 0, task: name }, async work => {
        const captured = await captureInventory(dir, name,
            [desktop(), ctest, '--test-dir', privateRoot(work, 0, tree), '--show-only=json-v1']);
        source = captured.source;
        if (source.tests.every(test => test.command)) {
            fs.writeFileSync(cache, captured.bytes);
            fs.writeFileSync(manifest, JSON.stringify({ key, sha256: captured.sha256 }));
        }
    });
    return source;
}

// Choose native CTest directories before launching CTest. The graph ID
// identifies the build, while the inventory ID also identifies the owner.
const { apps } = require('./layers.js');

function receivers(id, app, units, layers, rows) {
    const arch = id.slice(0, 3);
    const profile = id.slice(4);
    if (app) return [app];
    if (units) return units.filter(p => arch === 'x64' || p !== 'x86-core-whp');
    if (profiles[profile]) return [profiles[profile]];
    const available = packages.filter(p => arch === 'x64' || p !== 'x86-core-whp');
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
        const scratch = id.endsWith('-common') ? key + '-' + path.basename(graph.tree) :
            contract ? key + '-contract' : key;
        result.push([key, { id, tree, scratch, root: graph.tree, receiver, files,
            count: leaves.reduce((n, row) => n + Number(row[2]), 0) }]);
    }
    return result;
}

async function discover(dir, rows, build, app, units, layers = [], pcUnitsOnly = false) {
    const { ctest } = require('./cmake.js');
    const plans = new Map();
    const registrations = new Map();
    const graphsById = app ? require('./application.js').graphsForApp(rows, app) : graphs(build, rows, layers);
    const trees = new Map();
    for (const [id, graph] of graphsById) {
        const targets = receivers(id, app, units, layers, rows);
        for (const [key, tree] of ownerTrees(id, graph, targets, layers)) trees.set(key, tree);
    }
    const queue = [...trees].map(([id, { tree, files, scratch }]) => ({ dir, id, scratch, tree, files, ctest, pcUnitsOnly }));
    const inventories = new Map();
    await pool(queue, Number(process.env.NXVM_JOBS || 8), async request => {
        inventories.set(request.id, await discoverTree(request));
    });
    const groups = new Map();
    const scratch = path.join(require('./temp.js').current, 'graphs');
    const directories = new Set();
    for (const [key, { id, count, receiver }] of trees) {
        const { applies, tree } = graphsById.get(id);
        const base = path.join(scratch, path.basename(tree));
        directories.add(path.join(base, 'results'));
        directories.add(path.join(base, 'x86-core-soft', 'results'));
        const source = inventories.get(key);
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
        const plan = inventory(source, applies, (pcUnitsOnly && !id.endsWith('-runos')) || !!units);
        if (!groups.has(id)) groups.set(id, new Set());
        for (const group of plan.values()) groups.get(id).add(group);
        plans.set(key, plan);
    }
    for (const [id, graph] of graphsById)
        for (const group of graph.required)
            if (!groups.get(id)?.has(group)) throw Error(id + ' missing ' + group);
    for (const output of directories) fs.mkdirSync(output, { recursive: true });
    if (app && app !== 'runos') return { plans, trees, registrations };
    if (units) {
        for (const target of units) {
            for (const width of target === 'x86-core-whp' ? ['x64'] : ['x64', 'x86'])
                if (!plans.has(width + '-common.' + target))
                    throw Error('Missing independent ' + width + '-' + target);
        }
        return { plans, trees, registrations };
    }
    const runos = plans.get('x64-runos');
    for (const name of ['runos.guest-sp2', 'runos.guest-native', 'runos.guest-graphics',
        'runos.guest-qualify', 'runos.guest-dos'])
        if ((!layers.length || rows.some(row => row.app === 'runos')) && runos?.get(name) !== 'integration') throw new Error('Missing guest: ' + name);
    if (app || graphsById.size === 1) return { plans, trees, registrations };
    for (const layer of layers.length ? layers : packages) {
        if (apps.has(layer) || layer === 'host') {
            if (!rows.some(row => row.app === layer) && !(layer === 'runos' && plans.has('x64-runos')))
                throw Error('Missing App: ' + layer);
            continue;
        }
        for (const width of layer === 'x86-core-whp' ? ['x64'] : ['x64', 'x86']) {
            if (!plans.has(width + '-default.' + layer))
                throw Error('Missing embedded ' + width + '-' + layer);
        }
    }
    if (!layers.length) {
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
            for (const name of ['exe-nxvm.config', 'exe-nxvm.presentation', 'exe-nxvm.services', 'exe-nxvm.manifest', 'exe-nxvm.test-manifest',
                'repository.coverage', 'repository.handoff', 'repository.publication', 'repository.impact',
                'mynes.integration/NROM', 'myraidenii.integration/window', 'nxvm.integration/window']) {
                const key = width + '-default.' + (name.startsWith('exe-nxvm.') ? 'host' : name.split('.')[0]);
                if (!plans.get(key)?.has(name)) throw Error('Missing registration: ' + key + '/' + name);
            }
        }
    }
    return { plans, trees, registrations };
}

// Publication already proves host exports and the RunOS WHP link.
// Match the exact registered invocation and reject changed link outputs.
function preflightProofs(rows, chosen, trees, registrations) {
    const proofs = new Map(rows.filter(r => r.proof).map(r => [r.id + '/' + r.proof.name, r]));
    const proven = [];
    const pending = chosen.filter(({ id, name }) => {
        const row = proofs.get(trees.get(id).id + '/' + name);
        if (!row) return true;
        const { command } = registrations.get(id).get(name);
        if (JSON.stringify(command) !== JSON.stringify(row.proof.invocation)) return true;
        if (hash(row.binary) !== row.digest) throw Error('Changed preflight image: ' + row.binary);
        proven.push({ id, name, task: row.proof.task });
        return false;
    });
    return { pending, proven };
}

async function validate(dir, state, scope) {
    const { plans, trees, registrations } = await discover(dir, state.rows, state.build, state.app, state.packages, state.layers, state.pcUnitsOnly);
    const chosen = select(plans, scope.name);
    if (scope.name === 'l2' || scope.name === 'l3') {
        const covered = new Set(chosen.map(row => trees.get(row.id).receiver));
        for (const target of state.layers)
            if (!covered.has(target)) throw Error('Missing ' + scope.name + ' for ' + target);
    }
    const isolated = !!state.app || (state.layers?.length === 1 && apps.has(state.layers[0]));
    const { pending, proven } = preflightProofs(state.rows, chosen, trees, registrations);
    for (const proof of proven) proof.source = state.build;
    const requests = split(partition(pending, registrations), registrations, isolated);
    return { chosen, trees, registrations, requests, proven };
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
    // Lib's configure step already scanned real Types and Base providers.
    // Cached or staged graphs still need the full in-place self-test.
    delete env.LIB_TEST_CONFIGURED_ROOT;
    if (expected.includes('lib.types-layout-selftest') && graph.configured)
        env.LIB_TEST_CONFIGURED_ROOT = path.resolve('src/lib').replaceAll('\\', '/');
    delete env.NXVM_COMMON_BOUNDARIES;
    if (expected.includes('repository.shared-boundaries') && graph.commonBoundaries)
        env.NXVM_COMMON_BOUNDARIES = '1';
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

async function prove(dir, supervisor, { chosen, trees, requests, registrations, proven }, jobs = 8, app, layers = [], recovery) {
    const { cmake, ctest } = require('./cmake.js');
    fs.writeFileSync(path.join(dir, 'selection.json'), JSON.stringify(chosen));
    fs.writeFileSync(path.join(dir, 'owners.json'), JSON.stringify(requests));
    const widths = ['x64', 'x86'].filter(width =>
        !app && !layers.length && chosen.some(row => row.id === width + '-default.repository' && row.group === 'gate'));
    const configured = path.join(dir, 'configured.txt');
    if (fs.existsSync(configured)) {
        const roots = new Set(fs.readFileSync(configured, 'utf8').trim().split(/\r?\n/));
        for (const graph of trees.values()) graph.configured = roots.has(graph.root);
    }
    for (const row of requests.filter(r => r.expected.includes('repository.shared-boundaries'))) {
        const profile = row.id.split('.')[0];
        trees.get(row.id).commonBoundaries = ['lib', 'kvm', 'emulator', 'x86-debug', 'ibmpc-product'].every(owner =>
            chosen.some(c => c.id === profile + '.' + owner && c.name === owner + '.test-boundaries'));
    }
    const { measure, save } = require('./report.js').report(dir, requests, widths, proven);
    let session;
    try {
        const audits = widths.length === 2 ?
            require('../nxvm/verification_pair.js').joint(trees, requests, registrations) : null;
        if (audits) fs.writeFileSync(path.join(dir, 'specialized.json'), JSON.stringify(audits));
        async function specialized(request) {
            const { width, i } = request;
            const { root: tree } = trees.get(width + '-default.repository');
            const targets = !audits ? ['verify-current-specialized-gates'] :
                i ? audits.separate : [...audits.separate, ...audits.common];
            const budget = String(request.jobs);
            return require('./workspace.js').batch(dir, request, async work => {
                const log = await executeBatch(dir, request.task,
                    [supervisor, '--tray=false', '--timeout', '7200s', '--', desktop(), cmake, '--build', tree,
                        '--parallel', budget, '--target', ...targets],
                    undefined, { ...process.env, NXVM_JOBS: budget, NXVM_TEST_OUTPUT: work, TMP: work, TEMP: work, TMPDIR: work });
                const markers = [/Strict CPU smoke command audit passed: 44 target-local compile commands/,
                    /Direct-compilation matrix passed: [1-9]\d* rows, \d+ retained strict, \d+ deferred/];
                if (!i) markers.push(/Verified [1-9]\d* code and script files, 29 scalar probes/);
                for (const marker of markers)
                    if (!marker.test(log)) throw new Error('Missing audit marker: ' + marker);
            });
        }
        session = recovery && require('./recovery.js').session(dir, recovery.source,
            recovery.publication, requests, registrations, jobs, [supervisor, desktop()], recovery.leaves);
        const work = widths.map((width, i) => ({
            owner: 'repository', id: width + '-specialized', task: width + '-audit',
            group: 'gate', expected: [], locks: [], width, i,
            budget: Math.min(jobs, i && audits ? 1 : 2)
        }));
        for (const row of requests) if (!session || session.needs(row)) work.push(row);
        await schedule(work, jobs, request => measure(request.task, async () => {
            if (request.width) return specialized(request);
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
        return { selection: hash(path.join(dir, 'selection.json')), total: chosen.length, audits, proven };
    } finally {
        session?.save();
        save(session);
    }
}

module.exports = { pool, prove, validate, privateRoot, discoverTree, receivers, ownerTrees, preflightProofs };
