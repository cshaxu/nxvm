'use strict';

const assert = require('node:assert/strict');
const { execFileSync } = require('node:child_process');
const inventory = require('./verification_graph.js');
const { plan, verifyFiles, accept } = require('./verification_pair.js');
const cmake = execFileSync('where.exe', ['cmake.exe'], { encoding: 'utf8' }).split(/\r?\n/)[0];
const snapshot = inventory(true);
const rows = plan(snapshot, cmake);
const mixed = structuredClone(snapshot);
mixed.rows = mixed.rows.filter(r => r.target !== 'verify-static-source-checks');
mixed.rows.push({ target: 'verify-static-source-checks', group: 'single-width' });
assert.throws(() => plan(mixed, cmake), /mixed graph versions/);
assert.equal(rows.length, 27);
assert.throws(() => plan(snapshot, 'changed'), /Unexpected CMake/);
for (const field of ['group', 'target', 'file', 'scriptSha256', 'command']) {
    const other = structuredClone(snapshot);
    other.rows.find(r => r.target === rows[0].target)[field] = 'changed';
    assert.throws(() => plan(other, cmake), /cohort changed|Unexpected CMake/);
}
const files = Object.entries(snapshot.inputHashes);
verifyFiles(files);
assert.throws(() => verifyFiles([[files[0][0], 'changed']]), /Input changed/);
const lines = rows.flatMap(r => ['-- begin ' + r.target, '-- passed ' + r.target]);
const result = { status: 0, stdout: lines.join('\r\n') };
accept(result, rows);
assert.throws(() => accept({ ...result, status: 1 }, rows), /failed/);
assert.throws(() => accept({ ...result, status: null }, rows), /failed/);
for (const invalid of [lines.slice(1), [...lines, ...lines], [...lines].reverse()])
    assert.throws(() => accept({ status: 0, stdout: invalid.join('\n') }, rows), /Incomplete/);
console.log('Paired static checks: plan, input and receipt controls passed');
