'use strict';

// One evidence chain for test, delivery and explicit Git handoff.
const fs = require('node:fs');
const path = require('node:path');
const { randomUUID } = require('node:crypto');
const { git, head, branch, inputs, handoff } = require('./handoff.js');
const { hash, verify, publish, rollback } = require('./publication.js');
const { matrix } = require('./candidates.js');
const { impact, protect, preflight } = require('./impact.js');
const { execute } = require('./coverage.js');
const [entry, action = 'full', ...rest] = process.argv.slice(2);
const runos = require('./baseline.js').runosTask();
const delivery = entry === 'delivery';
const dir = path.resolve('build', 'run-' + randomUUID());
const lock = path.resolve('build/.qualification-lock');
const started = Date.now();
const receipt = { entry, action, rest, started, rc: 1 };
const read = file => JSON.parse(fs.readFileSync(file));
const save = (file, data) => fs.writeFileSync(file, JSON.stringify(data, null, 2), { flag: 'wx' });

function prior(id, phases) {
    if (!/^run-[a-f0-9-]{36}$/.test(id)) throw new Error('Expected run ID');
    const previous = read(path.resolve('build', id, 'receipt.json'));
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
    recovery.probes = current.probes;
}

async function check(state, recovery) {
    if (recovery) await bindTests(state, recovery);
    if (head() !== state.head || branch() !== state.ref || (!recovery && await inputs(state.outputs) !== state.inputs))
        throw new Error('Git baseline or build inputs changed');
    verify(state.rows, state.phase !== 'build' && delivery);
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
    const parallel = !whpOnly.length && product === 'all' && (!layers.length || layers.includes('nxvm')) && Number(process.env.NXVM_JOBS || 8) > 1;
    const driver = parallel ? [process.execPath, 'tools/shared/build_widths.js', cmake, output] :
        [cmake, '-DRECEIPT=' + output.replaceAll('\\', '/')];
    execute(output, 'build', [supervisor, '--tray=false', '--timeout', '7200s', '--', ...driver,
        '-DWHP_ONLY=' + whpOnly.join(';'), '-DSOFT_ONLY=' + softOnly.join(';'),
        '-DPC_UNITS_ONLY=' + (pcUnitsOnly ? 'ON' : 'OFF'), '-DPRODUCT=' + product, '-DLAYERS=' + layers.join(';'), '-DCOMPONENT=' + (component || ''), '-DQUALIFY=ON', '-DDELIVERY=' + (delivery ? 'ON' : 'OFF'),
        '-P', 'cmake/BuildProducts.cmake']);
}

async function common(dir, cmake, supervisor, scope, component) {
    assemble(cmake, supervisor, component ? 'component' : 'common', dir, component);
    const q = require('./qualification.js');
    const rows = fs.readFileSync(path.join(dir, 'common.txt'), 'utf8').trim().split(/\r?\n/).map(line => {
        const [id, tree] = line.split('|');
        return { id, tree };
    });
    const plan = await q.validate(dir, { rows, build: dir, component }, scope);
    return q.prove(dir, supervisor, plan, receipt.jobs);
}

async function build(cmake, supervisor, app, from, selection) {
    const scope = impact(process.env.NXVM_ACCEPTED_BASE, delivery, from);
    if (app) {
        scope.product = app;
        scope.outputs = scope.outputs.filter(f => f.startsWith('assets/' + app + '/'));
    }
    const { outputs, product, layers } = scope;
    if (layers.length === 1) app = product;
    const binding = {};
    const state = { binding, phase: 'build', build: dir, app, ...scope, head: head(), ref: branch(), inputs: await inputs(outputs, binding) };
    console.log('Affected owners', layers.length ? layers.join(',') : product, 'base', scope.baseline);
    receipt.impact = scope;
    preflight(scope.changed);
    if (!outputs.length) throw new Error('Missing receiver inventory');
    receipt.baseline = state.head;
    state.pcUnitsOnly = product === 'all' && layers.includes('nxvm') &&
        (selection?.name === 'small' || (selection?.name === 'medium' &&
            selection.names.every(n => n.startsWith('runos.'))));
    assemble(cmake, supervisor, product, dir, undefined, layers, state.pcUnitsOnly, scope);
    state.rows = matrix(dir, delivery, outputs);
    state.graph = graphFiles(dir, state.rows);
    for (const row of state.rows.filter(row => row.whp)) {
        const cache = fs.readFileSync(path.join(row.tree, 'CMakeCache.txt'), 'utf8');
        const tool = key => cache.match(new RegExp('^CMAKE_' + key + ':FILEPATH=(.+)$', 'm'))[1];
        execute(dir, row.app + '-links', [cmake, '-DNM=' + tool('NM'), '-DOBJDUMP=' + tool('OBJDUMP'),
            '-DBINARY=' + row.source, '-DOWNER=x86-core-whp', '-P', 'test/verify_machine_links.cmake']);
    }
    if (delivery) await check(state);
    return state;
}

function scopeOf([name = 'full', ...names]) {
    if (!delivery && name === 'unit') name = 'small';
    if (runos && delivery && name === 'medium' && !names.length) name = 'full';
    const valid = delivery ? ['small', 'medium', 'full'] : ['small', 'integration', 'full'];
    if (!valid.includes(name) || (name === 'medium') !== Boolean(names.length) ||
        new Set(names).size !== names.length || names.some(n => !/^\S+$/.test(n)))
        throw new Error('Invalid scope or integration names');
    const reason = process.env.NXVM_SELECTION_REASON || (name === 'medium' &&
        names.every(n => n.startsWith('runos.')) ? 'RunOS owner integration coverage' : undefined);
    if (name === 'medium' && !reason?.trim()) throw new Error('Set NXVM_SELECTION_REASON for medium');
    return { name, names, reason, runos };
}

function recover(id) {
    if (!/^run-[a-f0-9-]{36}$/.test(id)) throw new Error('Expected interrupted run ID');
    const transaction = path.resolve('build', id, 'release');
    if (['complete', 'rolled-back'].some(file => fs.existsSync(path.join(transaction, file))))
        throw new Error('Transaction already settled');
    const targets = git('ls-files', '-z').split('\0').filter(f => /^assets\/[^/]+\/[^/]+\.exe$/.test(f));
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
            !(delivery && action === 'recover' && rest[0] === path.basename(owner.dir)))
            throw new Error('Run delivery.cmd recover ' + path.basename(owner.dir));
        fs.renameSync(lock, path.join(dir, 'previous-lock'));
    }
    fs.mkdirSync(lock);
}

async function main() {
    if (!['test', 'delivery'].includes(entry)) throw new Error('Expected test or delivery');
    fs.accessSync('docs/runos/states/CURRENT.md');
    if (runos) console.log('RunOS packet: restrict integrations to x64-runos');
    const { cmake, ctest } = require('./cmake.js');
    const jobs = process.env.NXVM_JOBS || (delivery ? '8' : '4');
    if (!/^[1-8]$/.test(jobs)) throw Error('NXVM_JOBS must be between 1 and 8');
    process.env.NXVM_JOBS = jobs;
    receipt.jobs = Number(jobs);
    receipt.tools = { cmake, ctest, version: '4.4.1', node: process.version };
    const [id, ...args] = rest;
    if (delivery && action === 'recover' && !args.length) return recover(id);
    if (delivery && ['review', 'commit', 'push'].includes(action)) {
        const state = prior(id, ['tested']);
        // handoff verifies checkout, inputs and published hashes once.
        checkGraph(state);
        return handoff(state, action, args);
    }
    const supervisor = execute(dir, 'supervisor', [cmake, '-DHEADLESS_RUN_PRINT_PATH=ON',
        '-P', 'tools/shared/headless_run.cmake'], undefined, 30000).trim();
    if (!delivery && action === 'component') {
        if (!id || !/^[a-z0-9-]+$/.test(id)) throw Error('Expected component NAME [unit|integration|full]');
        return common(dir, cmake, supervisor, scopeOf(args), id);
    }
    if (!delivery && action === 'common')
        return common(dir, cmake, supervisor, scopeOf(rest.length ? rest : ['unit']));
    const app = !delivery && ['app', 'stack'].includes(action) ? id : undefined;
    if (['app', 'stack'].includes(action) && (!app || args.length > 1))
        throw Error('Expected test.cmd app NAME or test.cmd stack NAME');
    if (action === 'stack') {
        if (!git('ls-files', '--', 'assets/' + app).split('\n').some(file => file.endsWith('.exe')))
            throw Error('Unknown App: ' + app);
        const layer = path.join(dir, 'common');
        fs.mkdirSync(layer);
        receipt.common = await common(layer, cmake, supervisor, scopeOf(['unit']));
    }
    const from = !delivery && action === '--from';
    if (from && !id) throw Error('Expected --from OWNER');
    const staged = delivery && ['build', 'publish', 'test'].includes(action);
    if (staged && (action === 'publish' && args.length))
        throw new Error('Unexpected arguments');
    let recovery;
    if (staged && action === 'test') {
        recovery = { publication: id };
        if (args[0] === 'full' && args[1] === '--reuse-verifiers') {
            args.splice(1, 1);
            recovery.reuse = true;
        }
        if (args.at(-2) === '--resume') {
            const failed = args.pop();
            args.pop();
            if (!/^run-[a-f0-9-]{36}$/.test(failed)) throw Error('Expected failed test ID');
            recovery.source = path.resolve('build', failed);
            const old = read(path.join(recovery.source, 'receipt.json'));
            if (old.entry !== 'delivery' || old.action !== 'test' || old.rc !== 1 || old.rest[0] !== id)
                throw Error('Expected failed tests of the same publication');
        }
    }
    const scope = staged && action !== 'test' ? null : scopeOf(app || from || staged ? args : [action, ...rest]);
    receipt.scope = scope;
    const state = staged && action !== 'build' ? prior(id, [action === 'test' ? 'publish' : 'build']) :
        await build(cmake, supervisor, app, from ? id : undefined,
            staged && rest.length ? scopeOf(rest) : scope);
    if (action === 'build') return state;
    if (state.pcUnitsOnly && scope && (scope.name === 'full' ||
        scope.names.some(n => !n.startsWith('runos.'))))
        throw Error('Build omitted PC integrations. Build the requested support before testing.');
    if (staged) await check(state, scope?.name === 'full' ? recovery : undefined);
    const qualification = require('./qualification.js');
    const plan = scope && await qualification.validate(dir, state, scope);
    if (scope) await check(state);
    if (delivery && action !== 'test') {
        const transaction = path.join(dir, 'release');
        publish(transaction, state.rows);
        state.phase = 'publish';
        await check(state);
        if (action === 'publish') return state;
    }
    state.results = await qualification.prove(dir, supervisor, plan, receipt.jobs, state.app, state.layers, recovery);
    state.acceptance = { depth: runos && scope.name === 'full' ? 'runos' : scope.name, test: path.basename(dir), results: state.results };
    state.phase = 'tested';
    await check(state);
    return state;
}

async function start() {
    fs.mkdirSync(dir, { recursive: true });
    console.log('Evidence', path.basename(dir));
    let owned = false;
    try {
        acquire();
        owned = true;
        save(path.join(lock, 'owner.json'), { pid: process.pid, dir });
        receipt.state = await main();
        receipt.rc = 0;
    } catch (error) {
        receipt.error = error.stack;
        console.error(error);
        process.exitCode = 1;
    } finally {
        receipt.seconds = (Date.now() - started) / 1000;
        const file = path.join(dir, 'receipt.json');
        save(file, receipt);
        if (receipt.rc === 0 && delivery && action === 'publish')
            try { require('./baseline.js').recordPublication(file, receipt); }
            catch (error) { console.warn('Pending receipt unavailable:', error.message); }
        if (receipt.rc === 0 && delivery && action === 'push')
            try { require('./baseline.js').recordPush(file, receipt); }
            catch (error) { console.warn('Baseline unavailable:', error.message); }
        const release = path.join(dir, 'release');
        if (owned && (!fs.existsSync(path.join(release, 'journal.json')) ||
            ['complete', 'rolled-back'].some(file => fs.existsSync(path.join(release, file)))))
            fs.rmSync(lock, { recursive: true });
        console.log('Exit', receipt.rc, 'after', receipt.seconds, 'seconds');
    }
}
start().catch(error => { console.error(error); process.exitCode = 1; });
