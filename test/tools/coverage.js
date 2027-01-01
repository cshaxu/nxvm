'use strict';

const assert = require('node:assert/strict');
const { inventory, select } = require('../../tools/shared/coverage.js');
const entry = (name, ...value) => ({ name, command: [process.execPath],
    properties: [{ name: 'LABELS', value }] });
const parse = (...tests) => inventory({ kind: 'ctestInfo', version: { major: 1 }, tests });
const unit = entry('unit.cpu', 'unit');
const real = entry('integration.boot', 'integration', 'desktop');
const gate = entry('repository.source', 'gate');
// A PC unit build preserves registration identity without producing the omitted EXE.
const partial = { kind: 'ctestInfo', version: { major: 1 },
    tests: [unit, { ...real, command: undefined }] };
assert.throws(() => inventory(partial), /Unavailable test/);
assert.equal(inventory(partial, undefined, true).get(real.name), 'integration');
const plan = parse(unit, real, gate);
const mixed = new Map([
    ['x64-default', new Map([...plan, ['runos.shadow', 'integration']])],
    ['x64-runos', new Map([['runos.first', 'integration'], ['runos.second', 'integration'],
        ['other.desktop', 'integration']])]
]);
assert.deepEqual(select(mixed, 'full', []).map(x => x.name),
    [...plan.keys(), 'runos.shadow', 'runos.first', 'runos.second', 'other.desktop']);
assert.deepEqual(select(mixed, 'small', []).map(x => x.name), [unit.name, gate.name]);
assert.throws(() => select(mixed, 'medium'), /Invalid scope/);

const graphs = new Map(['x86', 'x64', 'x64-at'].map(id => [id, plan]));
for (const [scope, groups] of Object.entries({
    small: ['unit', 'gate'],
    integration: ['integration', 'gate'], full: ['unit', 'integration', 'gate']
})) {
    const rows = select(graphs, scope);
    assert.deepEqual(rows.map(row => row.group), [...groups, ...groups, ...groups]);
    assert.equal(new Set(rows.map(row => row.id + '/' + row.name)).size, rows.length);
}
const { products } = require('../../tools/shared/layers.js');
assert.deepEqual(products(['exe-nxvm', 'app-nes']), ['host', 'mynes']);
assert.equal(products([]).length, 9);
for (const ids of [['unknown'], ['mynes', 'app-nes'], ['all', 'exe-nxvm']])
    assert.throws(() => products(ids));
assert.throws(() => select(new Map([['x64-default.lib', plan]]), 'full'), /requires unit/);
const layers = new Map([['x64-default.lib', parse(unit)], ['x64-default.x86-core-base', parse(unit)], ['x64-default.platform', parse(real)], ['x64-default.host', plan],
    ['x64-default.repository', parse(entry('repository.handoff', 'unit'))],
    ['x64-default.mynes', parse(unit)]]);
const separate = ['foundation', 'l0', 'l1', 'l2', 'l3'].map(scope => select(layers, scope));
assert.deepEqual(separate.map(rows => rows.length), [1, 2, 1, 1, 2]);
assert.equal(separate[0][0].name, 'repository.handoff');
assert.equal(separate[3][0].id, 'x64-default.mynes');
assert.deepEqual(separate.flat().map(row => JSON.stringify(row)).sort(),
    select(layers, 'full').filter(row => row.group !== 'gate').map(row => JSON.stringify(row)).sort());
const { times } = require('../../tools/shared/report.js');
assert.deepEqual(times([{ start: 0, end: 500 }, { start: 250, end: 750 }, { start: 900, end: 1000 }, {}]),
    { activeSeconds: 0.85, batchSeconds: 1.1, spanSeconds: 1 });
for (const bad of [[], [real, real], [entry('a')], [entry('a', 'unit', 'integration')],
    [entry(unit.name, 'integration')], [{ ...unit, command: [] }],
    [{ ...unit, properties: [...unit.properties, { name: 'DISABLED', value: true }] }]])
    assert.throws(() => parse(...bad));

const fs = require('node:fs');
const path = require('node:path');
const { executeBatch } = require('../../tools/shared/coverage.js');
const { privateRoot, ownerTrees, discoverTree } = require('../../tools/shared/qualification.js');
const { cmake, ctest } = require('../../tools/shared/cmake.js');

// A root and a nested registration from one graph run concurrently.
// Relative file arguments fail if either test's working directory moves.

// Exercise the real slot owner independently of the caller's CTest root.
async function slots(dir) {
    const workspace = require('../../tools/shared/workspace.js');
    const clear = require('../../tools/shared/clear_build.js');
    const request = { owner: 'contract', id: 'fixture', task: 'trial', slot: 0 };
    const execute = action => workspace.batch(dir, request, action);
    let first;
    await execute(async root => {
        first = root;
        assert.throws(() => workspace.acquire(request.owner, request.id, 0), /EEXIST/);
        const peer = workspace.acquire(request.owner, request.id, 1);
        assert.notEqual(peer, root);
        workspace.release(peer);
        const nested = path.join(root, 'slot-0.ctest', 'Testing', 'Temporary');
        fs.mkdirSync(nested, { recursive: true });
        fs.writeFileSync(path.join(nested, 'LastTest.log'), 'old');
    });
    const check = () => clear(['--verify-slot', first], () => {});
    check();
    for (const reason of ['failure', 'timeout', 'canceled']) {
        await assert.rejects(execute(root => {
            assert.equal(root, first);
            assert.throws(check, /Active/);
            throw Error(reason);
        }), new RegExp(reason));
        check();
    }
    const file = path.join(first, 'external.txt');
    fs.writeFileSync(file, 'preserve', { flag: 'wx' });
    try {
        await assert.rejects(execute(() => assert.fail()), /Unowned/);
        assert.equal(fs.readFileSync(file, 'utf8'), 'preserve');
    } finally {
        fs.unlinkSync(file);
    }
    const child = require('node:child_process').spawnSync(process.execPath, ['-e', ''], { windowsHide: true });
    assert.equal(child.status, 0);
    const pid = String(child.pid);
    fs.writeFileSync(path.join(first, '.lease'), pid, { flag: 'wx' });
    fs.writeFileSync(path.join(first, '.closed'), pid, { flag: 'wx' });
    await execute(root => assert.equal(root, first));
    check();
    workspace.verify();
}

async function isolatedWriters() {
    const dir = require('../../tools/shared/workspace.js').fixture('ctest');
    const graph = path.join(dir, 'graph');
    const other = path.join(dir, 'other');
    const leaf = path.join(graph, 'nested');
    try {
        await slots(dir);
        fs.mkdirSync(graph);
        fs.writeFileSync(path.join(graph, 'registrations.txt'),
            'x86-core-soft|owners/x86-core-soft|1\nx86-core-soft|test/x86-core-soft|2\n');
        const receiver = 'x86-core-soft';
        const roots = [];
        for (const layers of [[], ['x86-core-whp'], []]) {
            const [[key, plan]] = ownerTrees('x64-default', { tree: graph }, [receiver], layers);
            assert.equal(key, 'x64-default.x86-core-soft');
            assert.equal(plan.count, layers.length ? 1 : 3);
            const request = { id: plan.scratch, owner: 'contract-mode', slot: 0, task: 'mode' };
            await require('../../tools/shared/workspace.js').batch(dir, request, root => {
                // The test harness itself can run under different CTest slots.
                const route = path.relative(graph, plan.tree);
                roots.push(privateRoot(root, 0, path.resolve(__dirname, route)));
                assert.throws(() => privateRoot(root, 0, other), /Unexpected CTest input/);
            });
        }
        assert.notEqual(roots[0], roots[1]);
        assert.equal(roots[0], roots[2]);
        fs.mkdirSync(leaf, { recursive: true });
        fs.mkdirSync(other);
        for (const [name, cwd] of [['top', graph], ['child', leaf], ['other', other]]) {
            fs.writeFileSync(path.join(cwd, name), name);
            fs.writeFileSync(path.join(cwd, 'CTestTestfile.cmake'),
                'add_test(' + name + ' [[' + cmake.replaceAll('\\', '/') + ']] -E cat ' + name + ')\n' +
                (cwd === graph ? 'subdirs("nested")\n' : ''));
        }
        const id = 'contract-inventory';
        const scratch = id + '-' + path.basename(path.dirname(dir));
        const discover = (key, files) => discoverTree({ dir, id: key, tree: graph, ctest, scratch, files });
        const listing = await discover(id);
        const bytes = fs.readFileSync(path.join(dir, id + '-list.log'));
        assert.deepEqual(JSON.parse(bytes), listing);
        assert.deepEqual(listing.tests.map(test => test.name), ['top', 'child']);
        const warm = id + '-warm';
        const nested = path.join(graph, 'nested');
        assert.deepEqual(await discover(warm, [nested, graph]), listing);
        assert.deepEqual(fs.readFileSync(path.join(dir, warm + '-list.log')), bytes);
        assert.equal(JSON.parse(fs.readFileSync(path.join(dir, warm + '-list.json'))).reused, true);
        const cache = path.join(graph, '.test-list');
        fs.appendFileSync(cache, 'corrupt');
        assert.deepEqual(await discover(id + '-repair'), listing);
        assert.deepEqual(fs.readFileSync(cache), bytes);
        fs.appendFileSync(path.join(nested, 'CTestTestfile.cmake'), '\n# changed leaf\n');
        assert.deepEqual(await discover(id + '-leaf', [nested]), listing);
        assert(!JSON.parse(fs.readFileSync(path.join(dir, id + '-leaf-list.json'))).reused);
        async function run(name, slot, tree) {
            const root = privateRoot(dir, slot, tree);
            await executeBatch(dir, name, [ctest, '--test-dir', root, '-R', '^' + name + '$',
                '--no-tests=error', '--output-junit', path.join(dir, name + '.xml')], [name], process.env);
            assert(fs.existsSync(path.join(root, 'Testing', 'Temporary', 'LastTest.log')));
            return root;
        }
        const results = await Promise.allSettled([run('top', 0, graph), run('child', 1, graph)]);
        for (const result of results) if (result.status === 'rejected') throw result.reason;
        assert.notEqual(results[0].value, results[1].value);
        const original = fs.readFileSync(path.join(dir, 'top.xml'));
        const { readCases } = require('../../tools/shared/coverage.js');
        const log = fs.readFileSync(path.join(dir, 'top.log'), 'utf8');
        const name = 'x86-core-soft.cpu/instructions-boundary';
        assert.throws(() => readCases(original.toString().replaceAll('top', name),
            log.replaceAll('top', name)), /missing CPU/);
        assert.equal(await run('other', 0, other), results[0].value);
        assert.deepEqual(fs.readFileSync(path.join(dir, 'top.xml')), original);
        for (const tree of [graph, other]) assert(!fs.existsSync(path.join(tree, 'Testing')));
    } finally {
        fs.rmSync(dir, { recursive: true });
    }
}

isolatedWriters().catch(error => { console.error(error); process.exitCode = 1; });
