'use strict';

const assert = require('node:assert/strict');
const { inventory, select } = require('../../tools/shared/coverage.js');
const entry = (name, ...value) => ({ name, command: [process.execPath],
    properties: [{ name: 'LABELS', value }] });
const parse = (...tests) => inventory({ kind: 'ctestInfo', version: { major: 1 }, tests });
const unit = entry('unit.cpu', 'unit');
const real = entry('integration.boot', 'integration', 'desktop');
const gate = entry('repository.source', 'checks');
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
assert.deepEqual(select(mixed, 'full', [], true).map(x => x.name),
    [unit.name, gate.name, 'runos.first', 'runos.second']);
assert.deepEqual(select(mixed, 'small', [], true).map(x => x.name), [unit.name, gate.name]);
assert.throws(() => select(mixed, 'medium', [real.name], true), /Unknown integration/);
assert(select(mixed, 'full', []).some(x => x.name === real.name));

const graphs = new Map(['x86', 'x64', 'x64-at'].map(id => [id, plan]));
for (const [scope, groups] of Object.entries({
    small: ['unit', 'checks'], medium: ['unit', 'integration', 'checks'],
    integration: ['integration', 'checks'], full: ['unit', 'integration', 'checks']
})) {
    const rows = select(graphs, scope, scope === 'medium' ? [real.name] : []);
    assert.deepEqual(rows.map(row => row.group), [...groups, ...groups, ...groups]);
    assert.equal(new Set(rows.map(row => row.id + '/' + row.name)).size, rows.length);
}
for (const names of [[], [real.name, real.name], ['unknown'], [unit.name], [gate.name]])
    assert.throws(() => select(graphs, 'medium', names));
for (const bad of [[], [real, real], [entry('a')], [entry('a', 'unit', 'integration')],
    [entry(unit.name, 'integration')], [{ ...unit, command: [] }],
    [{ ...unit, properties: [...unit.properties, { name: 'DISABLED', value: true }] }]])
    assert.throws(() => parse(...bad));

const fs = require('node:fs');
const path = require('node:path');
const { executeBatch } = require('../../tools/shared/coverage.js');
const { privateRoot } = require('../../tools/shared/qualification.js');
const { cmake, ctest } = require('../../tools/shared/cmake.js');

// A root and a nested registration from one graph run concurrently.
// Relative file arguments fail if either test's working directory moves.
async function isolatedWriters() {
    const dir = fs.mkdtempSync(path.resolve(process.env.NXVM_TEST_OUTPUT || path.join(__dirname, '../../build'), 'ctest-'));
    const graph = path.join(dir, 'graph');
    const other = path.join(dir, 'other');
    const leaf = path.join(graph, 'nested');
    try {
        fs.mkdirSync(leaf, { recursive: true });
        fs.mkdirSync(other);
        for (const [name, cwd] of [['top', graph], ['child', leaf], ['other', other]]) {
            fs.writeFileSync(path.join(cwd, name), name);
            fs.writeFileSync(path.join(cwd, 'CTestTestfile.cmake'),
                'add_test(' + name + ' [[' + cmake.replaceAll('\\', '/') + ']] -E cat ' + name + ')\n' +
                (cwd === graph ? 'subdirs("nested")\n' : ''));
        }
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
        assert.equal(await run('other', 0, other), results[0].value);
        assert.deepEqual(fs.readFileSync(path.join(dir, 'top.xml')), original);
        for (const tree of [graph, other]) assert(!fs.existsSync(path.join(tree, 'Testing')));
    } finally {
        fs.rmSync(dir, { recursive: true });
    }
}

isolatedWriters().catch(error => { console.error(error); process.exitCode = 1; });
