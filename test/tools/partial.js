'use strict';

// Disposable evidence exercises recovery only, never a delivery input.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { session, restore } = require('../../tools/shared/recovery.js');
const { hash } = require('../../tools/shared/publication.js');

const root = require('../../tools/shared/workspace.js').fixture('partial');
const row = { id: 'x64-default', task: 'unit-sample', group: 'unit',
    owner: 'x86-core-soft', expected: ['a', 'b', 'c'], locks: [] };
const tests = new Map(row.expected.map(name => [name, { name, command: ['probe'], properties: [] }]));
const lease = process.env.NXVM_QUALIFICATION_DIR;
function start(dir, source, jobs = 4) {
    process.env.NXVM_QUALIFICATION_DIR = dir;
    const result = session(dir, source, 'publication', [row], new Map([[row.id, tests]]), jobs, []);
    assert.equal(process.env.NXVM_QUALIFICATION_DIR, dir);
    return result;
}
let attempt = 0;
function fresh() {
    const dir = path.join(root, 'run-' + attempt++);
    fs.mkdirSync(dir);
    return dir;
}

function fixture(dir, names, failures = []) {
    const base = path.join(dir, row.task);
    const n = names.length, count = failures.length;
    fs.writeFileSync(base + '.txt', names.join('\n') + '\n');
    const log = names.map((name, i) => (i + 1) + '/' + n + ' Test #' + (i + 1) +
        ': ' + name + ' ....' + (failures.includes(name) ? '***Failed' : ' Passed') + ' 0.1 sec\n');
    fs.writeFileSync(base + '.log', log.join('') + Math.round(100 * (n - count) / n) +
        '% tests passed, ' + count + ' tests failed out of ' + n + '\n');
    const cases = names.map(name => '<testcase name="' + name + '" time="0.1" status="' +
        (failures.includes(name) ? 'fail"><failure message="Failed"/>' : 'run">') + '</testcase>');
    fs.writeFileSync(base + '.xml', '<testsuite disabled="0" skipped="0" tests="' + n +
        '" failures="' + count + '">' + cases.join('') + '</testsuite>');
    fs.writeFileSync(base + '.json', JSON.stringify({ name: row.task, rc: count ? 8 : 0,
        sha256: hash(base + '.log'), junit: hash(base + '.xml'), selection: hash(base + '.txt') }));
}

function fail(source, expected, failures) {
    const dir = fresh(), run = start(dir, source);
    assert.deepEqual(run.retry(row).expected, expected);
    fixture(dir, expected, failures);
    run.failed(row);
    run.save();
    return dir;
}

try {
    // Kill between batches, including an incomplete trailing journal write.
    const binary = path.join(root, 'process.exe');
    fs.writeFileSync(binary, 'original');
    tests.get('a').command.push('-DERROR_PROCESS=' + binary);
    const stopped = fresh(), active = start(stopped);
    fixture(stopped, row.expected);
    active.done(row);
    fs.appendFileSync(path.join(stopped, 'progress.jsonl'), '["torn"');
    const staging = path.join(stopped, 'progress.json.' + require('node:crypto').randomUUID() + '.tmp');
    fs.writeFileSync(staging, 'incomplete');
    assert.equal(restore(stopped), 'publication');
    assert.equal(fs.readFileSync(staging, 'utf8'), 'incomplete');
    assert(!start(fresh(), stopped).needs(row));
    fs.writeFileSync(binary, 'updated');
    assert(start(fresh(), stopped).needs(row));
    fs.writeFileSync(binary, 'original');
    fs.appendFileSync(path.join(stopped, row.task + '.log'), 'tampered');
    assert(start(fresh(), stopped).needs(row));
    const pending = fresh();
    start(pending);
    fixture(pending, row.expected);
    restore(pending);
    assert(start(fresh(), pending).needs(row));

    const first = fail(undefined, row.expected, ['b', 'c']);
    assert.throws(() => start(fresh(), first, 8), /job count changed/);
    // Another worker stopped the round before the retry was dispatched.
    const interrupted = fresh();
    start(interrupted, first).save();
    const second = fail(interrupted, ['b', 'c'], ['c']);
    const third = fail(second, ['c'], ['c']);
    const last = fresh(), retry = start(last, third);
    assert.deepEqual(retry.retry(row).expected, ['c']);
    fixture(last, ['c']);
    retry.done(row);
    assert.equal(restore(last), 'publication');

    // Another shard failed. Keep all three independently proven results.
    const resumed = fresh(), next = start(resumed, last);
    assert(!next.needs(row));
    next.save();
    const proof = JSON.parse(fs.readFileSync(path.join(resumed, 'progress.json'))).tasks[row.task];
    assert.deepEqual(proof.partial.passed, row.expected);
    assert.deepEqual(proof.partial.sources.map(s => s.run), [first, second, last].map(p => path.basename(p)));
    assert(!proof.receipt);
    assert(!start(fresh(), resumed).needs(row));
    fs.appendFileSync(path.join(second, row.task + '.xml'), 'tampered');
    assert.equal(start(fresh(), resumed).retry(row), row);

    tests.get('b').properties.push({ name: 'DEPENDS', value: ['a'] });
    const linked = fail(undefined, row.expected, ['b']);
    assert.equal(start(fresh(), linked).retry(row), row);
} finally {
    if (lease === undefined) delete process.env.NXVM_QUALIFICATION_DIR;
    else process.env.NXVM_QUALIFICATION_DIR = lease;
    fs.rmSync(root, { recursive: true });
}
