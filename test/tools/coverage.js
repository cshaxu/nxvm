'use strict';

const assert = require('node:assert/strict');
const { inventory, select } = require('../../tools/shared/coverage.js');
const entry = (name, ...value) => ({ name, command: [process.execPath],
    properties: [{ name: 'LABELS', value }] });
const parse = (...tests) => inventory(JSON.stringify({ kind: 'ctestInfo', version: { major: 1 }, tests }));
const unit = entry('unit.cpu', 'unit');
const real = entry('integration.boot', 'integration', 'desktop');
const gate = entry('repository.source', 'checks');
const plan = parse(unit, real, gate);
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
