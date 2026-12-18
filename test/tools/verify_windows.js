'use strict';

// The CLI accepts only the same JUnit and console names it discovered.
const assert = require('node:assert/strict');
const { inventory, reconcile, buildGroup } = require('../../tools/nxvm/verify_windows.js');
const list = '  Test #1: lib.a\n  Test #2: lib.b\n\nTotal Tests: 2\n';
const names = inventory(list);
const xml = '<testsuite tests="2" failures="0" disabled="0" skipped="0" time="1">' +
    names.map((name, i) => '<testcase name="' + name + '" status="run" time="' + i + '"></testcase>').join('') +
    '</testsuite>';
const log = '1/2 Test #2: lib.b .... Passed 1.00 sec\n2/2 Test #1: lib.a .... Passed 0.00 sec\n' +
    '100% tests passed, 0 tests failed out of 2\n';
assert.deepEqual(reconcile(names, xml, log), ['lib.b', 1]);
assert.deepEqual(reconcile(names, xml, log.replace(', 0 tests failed', '')), ['lib.b', 1]);
assert.throws(() => reconcile(names, xml, log.replace('0 tests failed', '1 tests failed')), /count/);
for (const invalid of ['', list.replace('lib.a', 'lib.b'), list.replace('Tests: 2', 'Tests: 3')])
    assert.throws(() => inventory(invalid), /plan/);
assert.throws(() => reconcile(['lib.a', 'lib.c'], xml, log), /selection/);
assert.throws(() => reconcile(names, xml, log.replace('lib.a', 'lib.b')), /disagree/);
for (const field of ['failures', 'disabled', 'skipped'])
    assert.throws(() => reconcile(names, xml.replace(field + '="0"', field + '="1"'), log), /nonzero/);

async function schedule() {
    for (const serial of [true, false]) {
        const events = [];
        await buildGroup('dir', 'supervisor', serial, ['x64', 'x86'], async ([, , width, jobs]) => {
            events.push(width + '/' + jobs);
            await Promise.resolve();
            events.push(width);
        });
        assert.deepEqual(events, serial ? ['x64/8', 'x64', 'x86/8', 'x86'] :
            ['x64/4', 'x86/4', 'x64', 'x86']);
    }
    const slots = [];
    await buildGroup('dir', 'supervisor', false, ['model', 'at', 'xt'],
        async ([, , profile, jobs]) => slots.push([profile, jobs]));
    assert.deepEqual(slots, [['model', 2], ['at', 2], ['xt', 2]]);
    for (const bad of ['x86', 'x64']) {
        let finished = false;
        await assert.rejects(buildGroup('dir', 'supervisor', false, ['x64', 'x86'], async ([, , width]) => {
            if (width === bad) throw new Error('build failed');
            await new Promise(resolve => setImmediate(resolve));
            finished = true;
        }), /build failed/);
        assert(finished);
    }
}
schedule().catch(error => { console.error(error); process.exitCode = 1; });
