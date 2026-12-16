'use strict';

// Read-only checks. Optional independent observations are used only after
// fixing the order and slot count. No test command is executed.
const assert = require('node:assert/strict');
const { readStep, underBuild } = require('./verification_audit.js');
const { plan, budgets, schedule, outputs, concurrency } = require('./verification_parallel.js');

const [baseline, independent, extra] = process.argv.slice(2);
if (!baseline || extra) throw new Error('Expected aggregate receipt directory and optional standalone directory');
const fixture = seconds => seconds.map((time, i) => ({ width: i % 2 ? 'x86' : 'x64', seconds: time }));
for (const bad of [1, 9, 2.5, NaN]) assert.throws(() => budgets(fixture([2, 1]), bad));
assert.equal(budgets(fixture([100, 51, 50]), 3).selected.slots, 2);
assert.equal(budgets(fixture([100, 54, 50]), 3).selected.slots, 3);
assert.equal(budgets(fixture([10, 10, 10, 10]), 8).selected.slots, 4);
const trace = ['Start 1: x86.a', 'Start 2: x64.b', 'Start 3: x64.c',
    '1/3 Test #2: x64.b ... Passed', '2/3 Test #3: x64.c ... Passed',
    '3/3 Test #1: x86.a ... Passed'].join('\n');
assert.throws(() => concurrency(trace, 2), /slot trace/);
assert.deepEqual(concurrency(trace, 3), { peak: 3, overlap: true });

const base = underBuild(baseline);
const small = plan(base);
const rows = plan(base, true);
assert.equal(small.length, 16);
assert.equal(rows.length, 54);
assert.equal(new Set(rows.map(r => r.name)).size, 54);
assert.equal(new Set(rows.map(r => r.local)).size, 54);
assert.deepEqual(rows.filter(r => small.some(s => s.name === r.name)), small);
for (const { slots, pooled, separate, lowerBound } of budgets(rows, 8).estimates) {
    assert.ok(pooled >= lowerBound - 1e-8 && separate >= lowerBound - 1e-8);
    assert.equal(budgets(rows, slots).selected.slots <= slots, true);
}

if (independent) {
    const orders = [4, 6, 8].map(cap => budgets(rows, cap).selected.slots);
    const observations = new Map();
    for (const width of ['x64', 'x86']) {
        const step = readStep(underBuild(independent), width + '-x86-core-soft', '', { includeXml: true });
        const markers = outputs(step.xml);
        for (const [name, seconds] of step.cases)
            observations.set(width + '.' + name, { seconds, output: markers.get(name) });
    }
    const replay = rows.map(row => {
        const sample = observations.get(row.name);
        assert.equal(sample?.output, row.output, row.name);
        return { ...row, seconds: sample.seconds };
    });
    for (const slots of orders) {
        const separate = ['x64', 'x86'].reduce((sum, width) =>
            sum + schedule(replay.filter(r => r.width === width), slots), 0);
        console.log({ slots, modeledSeconds: { separate, pooled: schedule(replay, slots) } });
    }
}
console.log('Slot limits, overlap, roster and scheduling bounds passed');
