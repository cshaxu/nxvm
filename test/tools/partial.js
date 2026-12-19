'use strict';

// Disposable evidence exercises recovery only, never a delivery input.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { session } = require('../../tools/shared/recovery.js');
const { hash } = require('../../tools/shared/publication.js');

const root = fs.mkdtempSync(path.resolve(__dirname, '../../build/partial-'));
const row = { id: 'x64-default', task: 'unit-sample', group: 'unit',
    owner: 'x86-core-soft', expected: ['a', 'b'], locks: [] };
const tests = new Map(row.expected.map(name => [name, { name, command: ['probe'], properties: [] }]));
const start = (dir, source) => session(dir, source, 'publication', [row], new Map([[row.id, tests]]), 4, []);
const fresh = () => fs.mkdtempSync(path.join(root, 'run-'));

function fixture(dir, fail) {
    const base = path.join(dir, row.task);
    fs.writeFileSync(base + '.txt', fail ? 'a\nb\n' : 'b\n');
    fs.writeFileSync(base + '.log', fail ?
        '1/2 Test #1: a .... Passed 0.1 sec\n2/2 Test #2: b ....***Failed 0.1 sec\n' +
        '50% tests passed, 1 tests failed out of 2\n' :
        '1/1 Test #2: b .... Passed 0.1 sec\n100% tests passed out of 1\n');
    fs.writeFileSync(base + '.xml', '<testsuite disabled="0" skipped="0" ' + (fail ?
        'tests="2" failures="1"><testcase name="a" time="0.1" status="run"></testcase>' +
        '<testcase name="b" time="0.1" status="fail"><failure message="Failed"/>' :
        'tests="1" failures="0"><testcase name="b" time="0.1" status="run">') +
        '</testcase></testsuite>');
    fs.writeFileSync(base + '.json', JSON.stringify({ name: row.task, rc: fail ? 8 : 0,
        sha256: hash(base + '.log'), junit: hash(base + '.xml'), selection: hash(base + '.txt') }));
}

try {
    const first = fresh(), second = fresh();
    const original = start(first);
    fixture(first, true);
    original.failed(row);
    original.save();
    const next = start(second, first);
    assert.deepEqual(next.retry(row).expected, ['b']);
    fixture(second, false);
    next.done(row);
    next.save();
    const proof = JSON.parse(fs.readFileSync(path.join(second, 'progress.json'))).tasks[row.task];
    assert.deepEqual(proof.partial.passed, ['a']);
    assert.equal(proof.partial.source, path.basename(first));
    assert(!proof.receipt && proof.partial.retryReceipt);
    assert.equal(start(fresh(), second).retry(row), row);
    fs.appendFileSync(path.join(first, row.task + '.xml'), 'tampered');
    assert.equal(start(fresh(), first).retry(row), row);

    tests.get('b').properties.push({ name: 'DEPENDS', value: ['a'] });
    const linked = fresh();
    fixture(linked, true);
    const dependent = start(linked);
    dependent.failed(row);
    dependent.save();
    assert.equal(start(fresh(), linked).retry(row), row);
} finally {
    fs.rmSync(root, { recursive: true });
}
