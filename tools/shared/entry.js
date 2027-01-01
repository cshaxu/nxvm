'use strict';

// One evidence chain for test, delivery and explicit Git handoff.
const fs = require('node:fs');
const path = require('node:path');
const { randomUUID } = require('node:crypto');
const { git, head, branch, inputs, handoff } = require('./handoff.js');
const { hash, verify, publish, rollback } = require('./publication.js');
const { matrix } = require('./candidates.js');
const { impact, protect, preflight, receiverOwner, receiverFiles } = require('./impact.js');
const { execute, executeBatch } = require('./coverage.js');
const [entry, verb = 'full', ...rest] = process.argv.slice(2);
const action = verb.toLowerCase();
const delivery = entry === 'delivery';
const temp = require('./temp.js');
const dir = path.resolve(temp.root, 'run-' + randomUUID());
const lock = path.join(temp.root, '.qualification-lock');
const started = Date.now();
const receipt = { entry, action, rest, started, rc: 1 };
const read = file => JSON.parse(fs.readFileSync(file));
const save = (file, data) => fs.writeFileSync(file, JSON.stringify(data, null, 2), { flag: 'wx' });

let last = started;
receipt.phases = {};
function mark(key) {
    const now = Date.now();
    receipt.phases[key] = (now - last) / 1000;
    last = now;
}

// A one-command full delivery has the same retry boundary as staged
// publication. The snapshot precedes any mutable test state.
function checkpoint(state) {
    const publication = 'run-' + randomUUID();
    const root = path.resolve(temp.root, publication);
    fs.mkdirSync(root);
    const file = path.join(root, 'receipt.json');
    const record = { ...receipt, action: 'publish', rest: [path.basename(dir)],
        rc: 0, state, seconds: (Date.now() - started) / 1000 };
    save(file, record);
    receipt.publication = publication;
    console.log('Publication', publication);
    require('./baseline.js').recordPublication(file, record);
    return { publication, leaves: state.binding.leaves };
}

function prior(id, phases) {
    if (!/^run-[a-f0-9-]{36}$/.test(id)) throw new Error('Expected run ID');
    const previous = read(path.resolve(temp.root, id, 'receipt.json'));
    if (previous.rc || previous.entry !== 'delivery' || !phases.includes(previous.state?.phase))
        throw new Error('Unsuccessful or inapplicable predecessor');
    return previous.state;
}

// On explicit continuation of a full repository release, distinguish
// the exact test tree from the inputs that produced the binaries.
async function bindTests(state, recovery) {
    const current = {};
    const exact = await inputs(state.outputs, current);
    if (state.inputs !== exact) {
        const prior = state.binding;
        if (!recovery.source || !prior || state.layers.length || prior.fixed !== current.fixed ||
            Object.keys(prior.leaves).join('\n') !== Object.keys(current.leaves).join('\n'))
            throw Error('Build inputs or coverage changed. Start a new build.');
        const changed = Object.keys(current.leaves).filter(f => current.leaves[f] !== prior.leaves[f]);
        console.log('Revalidating changed test inputs', changed);
        state.revalidated = { source: recovery.source, changed, original: state.inputs };
        state.inputs = exact;
        state.binding = current;
    }
    recovery.leaves = current.leaves;
}

async function check(state, recovery) {
    if (recovery) await bindTests(state, recovery);
    if (head() !== state.head || branch() !== state.ref || (!recovery && await inputs(state.outputs) !== state.inputs))
        throw new Error('Git baseline or build inputs changed');
    verify(state.rows, state.phase !== 'build' && delivery && !state.testOnly);
    checkGraph(state);
}

function checkGraph(state) {
    protect(state);
    for (const [file, digest] of Object.entries(state.graph))
        if (hash(file) !== digest) throw new Error('Build graph changed: ' + file);
}

function graphFiles(root, rows) {
    const files = [path.join(root, 'final.txt')];
    const trees = new Set(rows.map(row => row.tree));
    const machineUnits = path.join(root, 'machine-units.txt');
    if (fs.existsSync(machineUnits)) {
        files.push(machineUnits);
        trees.add(fs.readFileSync(machineUnits, 'utf8').trim());
    }
    if (fs.existsSync(path.join(root, 'soft-check.txt'))) {
        files.push(path.join(root, 'soft-check.txt'));
        trees.add(fs.readFileSync(files.at(-1), 'utf8').trim());
    }
    if (fs.existsSync(path.join(root, 'packages.txt'))) {
        const packages = path.join(root, 'packages.txt');
        files.push(packages);
        for (const line of fs.readFileSync(packages, 'utf8').trim().split(/\r?\n/))
            trees.add(line.split('|')[1]);
    }
    for (const tree of trees) {
        const index = path.join(tree, 'registrations.txt');
        if (fs.existsSync(index)) files.push(index);
        for (const file of ['build.ninja', 'CMakeCache.txt', 'CTestTestfile.cmake'])
            files.push(path.join(tree, file));
    }
    return Object.fromEntries(files.map(file => [file, hash(file)]));
}

function assemble(cmake, supervisor, product, output = dir, component, layers = [], pcUnitsOnly = false, variants = {}) {
    const { whpOnly = [], softOnly = [] } = variants;
    const parallel = !whpOnly.length && !require('./registrations').policies[product]?.software && (delivery || product === 'all' || product === 'common') && Number(process.env.NXVM_JOBS || 8) > 1;
    const driver = parallel ? [process.execPath, 'tools/shared/build_widths.js', cmake, output] :
        [cmake, '-DRECEIPT=' + output.replaceAll('\\', '/')];
    execute(output, 'build', [supervisor, '--tray=false', '--timeout', '7200s', '--', receipt.tools.desktop, ...driver,
        '-DWHP_ONLY=' + whpOnly.join(';'), '-DSOFT_ONLY=' + softOnly.join(';'), '-DTIER=' + (variants.tier || ''),
        '-DPC_UNITS_ONLY=' + (pcUnitsOnly ? 'ON' : 'OFF'), '-DPRODUCT=' + product, '-DLAYERS=' + layers.join(';'), '-DCOMPONENT=' + (component || ''), '-DQUALIFY=ON', '-DDELIVERY=' + (delivery && !variants.testOnly ? 'ON' : 'OFF'),
        '-P', 'cmake/BuildProducts.cmake']);
}

async function units(dir, cmake, supervisor, tier, component) {
    const { ab, cd } = require('./owners.js');
    const owner = component === 'exe-nxvm' ? 'host' : component;
    const packages = tier === 'l0' ? ab : cd;
    if (component && (!packages.includes(owner) || component === 'host'))
        throw Error('Unknown ' + tier + ' component: ' + component);
    assemble(cmake, supervisor, component ? 'component' : 'common', dir, component, [], false, { tier });
    const q = require('./qualification.js');
    const rows = fs.readFileSync(path.join(dir, 'common.txt'), 'utf8').trim().split(/\r?\n/).map(line => {
        const [id, tree] = line.split('|');
        return { id, tree };
    });
    const plan = await q.validate(dir, { rows, build: dir, packages: owner ? [owner] : packages }, { name: tier });
    return q.prove(dir, supervisor, plan, receipt.jobs);
}

async function build(cmake, supervisor, targets, from, selection) {
    const scope = impact(process.env.NXVM_ACCEPTED_BASE, delivery, from, targets);
    if (scope.assetsOnly) {
        console.log('Only asset or documentation edits. No product build, publication or tests.');
        return { ...scope, phase: 'assets' };
    }
    const { outputs, product, layers } = scope;
    const app = layers.length === 1 && product !== 'all' ? product : undefined;
    if (!outputs.some(file => receiverOwner(file) === 'host')) {
        for (const width of ['32', '64']) {
            if (!outputs.some(file => file.endsWith(width + '.dll') ||
                (width === '64' && file.endsWith('whp.dll')))) continue;
            const file = 'assets/nxvm' + width + '.exe';
            if (!fs.lstatSync(file).isFile() || git('hash-object', file) !== git('rev-parse', 'HEAD:' + file))
                throw Error('Installed frontend differs from committed release: ' + file);
            require('./publication.js').inspect(file, width === '64' ? 'x64' : 'x86', false, 0, Date.now());
        }
    }
    const binding = {};
    const state = { binding, phase: 'build', build: dir, app, ...scope, head: head(), ref: branch(), inputs: await inputs(outputs, binding) };
    console.log('Affected owners', layers.length ? layers.join(',') : product, 'base', scope.baseline);
    receipt.impact = scope;
    preflight(scope.changed);
    if (!outputs.length) throw new Error('Missing receiver inventory');
    receipt.baseline = state.head;
    state.pcUnitsOnly = product === 'all' && layers.includes('nxvm') &&
        (selection?.name === 'small' || selection?.name === 'l2');
    mark('prepare');
    assemble(cmake, supervisor, product, dir, undefined, layers, state.pcUnitsOnly, scope);
    mark('build');
    state.rows = matrix(dir, delivery && !scope.testOnly, outputs);
    state.graph = graphFiles(dir, state.rows);
    const caches = new Map();
    await require('./qualification.js').pool([...state.rows], receipt.jobs, async row => {
        if (!caches.has(row.tree)) caches.set(row.tree, fs.readFileSync(path.join(row.tree, 'CMakeCache.txt'), 'utf8'));
        const cache = caches.get(row.tree);
        const tool = key => cache.match(new RegExp('^CMAKE_' + key + ':FILEPATH=(.+)$', 'm'))[1];
        const command = cache.match(/^CMAKE_COMMAND:INTERNAL=(.+)$/m)[1];
        async function audit(task, args, script, name) {
            const invocation = [command, ...args, '-P', path.resolve(script).replaceAll('\\', '/')];
            await executeBatch(dir, task, [receipt.tools.desktop, ...invocation]);
            if (name) row.proof = { name, task, invocation };
        }
        await audit(path.basename(row.target) + '-services', ['-DIMAGE=' + row.binary, '-DOBJDUMP=' + tool('OBJDUMP'),
            '-DWIDTH=' + (row.arch === 'x64' ? 64 : 32)], 'test/exe-nxvm/verify_services.cmake',
            row.app === 'host' && 'exe-nxvm.services');
        if (!row.whp) return;
        await audit(row.app + '-links', ['-DNM=' + tool('NM'), '-DOBJDUMP=' + tool('OBJDUMP'),
            '-DOWNER=x86-core-whp', '-DBINARY=' + row.binary], 'test/verify_machine_links.cmake',
            require('./registrations').policies[row.app]?.linkProof || false);
    });
    mark('candidates');
    if (action === 'build') await check(state);
    return state;
}

function scopeOf([name = 'full', ...extra], independent = false) {
    if (!delivery && name === 'unit') name = 'small';
    if (extra.length || (!independent && ['foundation', 'l2', 'l3'].includes(name)) || !(delivery ? ['small', 'full'] :
        ['small', 'integration', 'full', 'foundation', 'l2', 'l3']).includes(name))
        throw Error('Invalid suite or layer: ' + name);
    return { name };
}

function recover(id, slots) {
    if (!/^run-[a-f0-9-]{36}$/.test(id)) throw new Error('Expected interrupted run ID');
    const source = path.join(temp.root, id);
    const transaction = path.join(source, 'release');
    const settled = ['complete', 'rolled-back'].some(file => fs.existsSync(path.join(transaction, file)));
    if (slots) {
        if (!settled && fs.existsSync(path.join(transaction, 'journal.json')))
            throw Error('Recover publication first: ' + id);
        const file = path.join(source, 'receipt.json');
        if (fs.existsSync(file) && read(file).rc !== 1) throw Error('Expected an interrupted run');
        const moved = require('./workspace.js').recover(source);
        if (!fs.existsSync(file)) {
            const old = read(path.join(source, 'coordinator.json'));
            const publication = require('./recovery.js').restore(source);
            save(file, { ...old, publication, rc: 1, error: 'Interrupted qualification' });
            if (publication) console.log('Interrupted publication', publication);
        }
        console.log('Preserved interrupted slots', moved);
        return { phase: 'recovered', id, moved };
    }
    if (settled)
        throw new Error('Transaction already settled');
    const targets = receiverFiles();
    rollback(transaction, targets);
    return { phase: 'recovered', id };
}

function acquire() {
    if (fs.existsSync(lock)) {
        const owner = read(path.join(lock, 'owner.json'));
        try {
            process.kill(owner.pid, 0);
            throw new Error('Active qualification: ' + owner.dir);
        } catch (error) {
            if (error.code !== 'ESRCH') throw error;
        }
        const transaction = path.join(owner.dir, 'release');
        if (fs.existsSync(path.join(transaction, 'journal.json')) &&
            !['complete', 'rolled-back'].some(file => fs.existsSync(path.join(transaction, file))) &&
            !(delivery && action === 'recover' && rest.length === 1 && rest[0] === path.basename(owner.dir)))
            throw new Error('Run delivery.cmd recover ' + path.basename(owner.dir));
        fs.renameSync(lock, path.join(dir, 'previous-lock'));
    }
    fs.mkdirSync(lock);
}

async function main() {
    if (!['test', 'delivery'].includes(entry)) throw new Error('Expected test or delivery');
    const { cmake, ctest } = require('./cmake.js');
    const jobs = process.env.NXVM_JOBS || '8';
    if (!/^[1-8]$/.test(jobs)) throw Error('NXVM_JOBS must be between 1 and 8');
    process.env.NXVM_JOBS = jobs;
    receipt.jobs = Number(jobs);
    receipt.tools = { cmake, ctest, node: process.execPath };
    const [id, ...args] = rest;
    const whole = rest.length === 1 && id === 'all';
    if (delivery && action === 'recover') {
        if (args.length && (args.length !== 1 || args[0] !== '--tasks-exited'))
            throw Error('Expected recover RUN-ID [--tasks-exited]');
        return recover(id, args.length);
    }
    if (delivery && ['review', 'commit', 'commit-push', 'push'].includes(action)) {
        const state = prior(id, ['tested']);
        // handoff verifies checkout, inputs and published hashes once.
        checkGraph(state);
        return handoff(state, action, args, committed => {
            const id = 'run-' + randomUUID();
            const root = path.resolve(temp.root, id);
            fs.mkdirSync(root);
            save(path.join(root, 'receipt.json'), { ...receipt, action: 'commit', rc: 0,
                seconds: (Date.now() - started) / 1000, state: committed });
            receipt.commit = id;
            console.log('Commit receipt', id);
        });
    }
    receipt.tools.desktop = require('./desktop.js').desktop();
    const identity = require('node:child_process').execFileSync(receipt.tools.desktop,
        ['--desktop-name'], { windowsHide: true, encoding: 'utf8' }).trim();
    if (!/^test-probe-\d+-\d+$/.test(identity)) throw Error('Run through the private desktop entry');
    receipt.coordinatorDesktop = identity;
    save(path.join(dir, 'coordinator.json'), { entry, action, rest, started,
        id: path.basename(dir), pid: process.pid, launcher: process.ppid });
    const supervisor = execute(dir, 'supervisor', [cmake, '-DHEADLESS_RUN_PRINT_PATH=ON',
        '-P', 'tools/shared/headless_run.cmake'], undefined, 30000).trim();
    mark('foundation');
    if (!delivery && action === 'component') {
        if (!id || args.length > 1 || !['unit', 'full', undefined].includes(args[0]))
            throw Error('Expected component NAME [unit|full]');
        return units(dir, cmake, supervisor, require('./owners.js').cd.includes(id) ? 'l1' : 'l0', id);
    }
    if (!delivery && (action === 'l0' || action === 'l1')) {
        if (args.length) throw Error('Expected a single public component or all');
        return units(dir, cmake, supervisor, action, whole ? undefined : id);
    }
    const { products } = require('./layers.js');
    const app = action === 'app' || (!delivery && action === 'stack') ? products([id])[0] : undefined;
    if (['app', 'stack'].includes(action) && (!app || args.length > (delivery ? 0 : 1)))
        throw Error('Expected an eligible App name and supported scope');
    if (action === 'stack') {
        if (!receiverFiles().some(file => receiverOwner(file) === app))
            throw Error('Unknown App: ' + app);
        for (const tier of ['l0', 'l1']) {
            const layer = path.join(dir, tier);
            fs.mkdirSync(layer);
            receipt[tier] = await units(layer, cmake, supervisor, tier);
        }
    }
    const from = !delivery && action === '--from';
    if (from && !id) throw Error('Expected --from OWNER');
    const staged = delivery && ['build', 'publish', 'test'].includes(action);
    if (staged && (action === 'publish' && args.length))
        throw new Error('Unexpected arguments');
    let recovery;
    if (staged && action === 'test') {
        recovery = { publication: id };
        if (args.at(-2) === '--resume') {
            const failed = args.pop();
            args.pop();
            if (!/^run-[a-f0-9-]{36}$/.test(failed)) throw Error('Expected failed test ID');
            recovery.source = path.resolve(temp.root, failed);
            const old = read(path.join(recovery.source, 'receipt.json'));
            const publication = old.action === 'test' ? old.rest[0] : old.publication;
            if (old.entry !== 'delivery' || old.rc !== 1 || publication !== id)
                throw Error('Expected failed tests of the same publication');
        }
    }
    let targets;
    let options = rest;
    if (app) targets = [app];
    else if (action === 'foundation') {
        if (rest.length && !whole) throw Error('Expected foundation [all]');
        targets = 'all';
        options = [];
    } else if (action === 'l2' || action === 'l3') {
        targets = whole || !rest.length ? 'all' : products(rest);
        if (action === 'l2' && targets.includes('host')) throw Error('Use L0 for exe-nxvm units');
        options = [];
    } else if (action === 'small' || action === 'full') {
        if (rest.length) targets = whole ? 'all' : products(rest);
        options = [];
    }
    const scope = staged && action !== 'test' ? null :
        scopeOf(app || from || staged ? args : [action, ...options], !app && !from && !staged);
    receipt.scope = scope;
    const state = staged && action !== 'build' ? prior(id, [action === 'test' ? 'publish' : 'build']) :
        await build(cmake, supervisor, targets, from ? id : undefined,
            staged && rest.length ? scopeOf(rest) : scope);
    if (action === 'build' || state.phase === 'assets') return state;
    if (state.pcUnitsOnly && scope?.name === 'full')
        throw Error('Build omitted PC integrations. Build the requested support before testing.');
    if (staged) await check(state, scope?.name === 'full' ? recovery : undefined);
    const qualification = require('./qualification.js');
    mark('preflight');
    const plan = scope && await qualification.validate(dir, state, scope);
    if (scope) mark('discovery');
    if (scope && !staged) {
        await check(state);
        mark('verified');
    }
    if (delivery && action !== 'test') {
        const transaction = path.join(dir, 'release');
        if (state.testOnly) console.log('Test inputs only. Preserving all installed images.');
        else publish(transaction, state.rows);
        state.phase = 'publish';
        mark('publication');
        if (action === 'publish') {
            await check(state);
            return state;
        }
    }
    if (!staged && delivery && scope.name === 'full') recovery = checkpoint(state);
    if (recovery) mark('checkpoint');
    state.results = await qualification.prove(dir, supervisor, plan, receipt.jobs, state.app, state.layers, recovery);
    mark('tests');
    state.acceptance = { depth: scope.name, test: path.basename(dir), results: state.results };
    state.phase = 'tested';
    await check(state);
    return state;
}

async function start() {
    if ('NXVM_TEST_OUTPUT' in process.env) throw Error('NXVM_TEST_OUTPUT is reserved for leased slots');
    temp.prepare();
    temp.check();
    fs.mkdirSync(dir);
    console.log('Evidence', path.basename(dir));
    let owned = false;
    try {
        acquire();
        owned = true;
        save(path.join(lock, 'owner.json'), { pid: process.pid, dir });
        process.env.NXVM_QUALIFICATION_DIR = dir;
        receipt.state = await main();
        require('./workspace.js').verify();
        temp.check();
        receipt.rc = 0;
    } catch (error) {
        receipt.error = error.stack;
        console.error(error);
        process.exitCode = 1;
    } finally {
        mark(receipt.rc ? 'failed' : 'finish');
        console.log('Phase seconds', receipt.phases);
        receipt.seconds = (Date.now() - started) / 1000;
        const file = path.join(dir, 'receipt.json');
        save(file, receipt);
        if (receipt.rc === 0 && delivery && action === 'publish')
            try { require('./baseline.js').recordPublication(file, receipt); }
            catch (error) { console.warn('Pending receipt unavailable:', error.message); }
        if (receipt.rc === 0 && delivery && ['push', 'commit-push'].includes(action))
            try {
                if (require('./baseline.js').recordPush(file, receipt))
                    require('./clear_build.js').expireArchive(true, row => console.log('Expired', row.id), true);
            } catch (error) { console.warn('Acceptance or archive maintenance failed:', error.message); }
        const release = path.join(dir, 'release');
        if (owned && (!fs.existsSync(path.join(release, 'journal.json')) ||
            ['complete', 'rolled-back'].some(file => fs.existsSync(path.join(release, file)))))
            fs.rmSync(lock, { recursive: true });
        console.log('Exit', receipt.rc, 'after', receipt.seconds, 'seconds');
    }
}
start().catch(error => { console.error(error); process.exitCode = 1; });
