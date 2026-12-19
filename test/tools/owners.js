'use strict';

const assert = require('node:assert/strict');
const { partition } = require('../../tools/shared/owners.js');
const { schedule } = require('../../tools/shared/schedule.js');
const { session } = require('../../tools/shared/recovery.js');
const { hash } = require('../../tools/shared/publication.js');
const fs = require('node:fs');
const path = require('node:path');
const id = 'x64-default';
const root = fs.mkdtempSync(path.resolve(__dirname, '../../build', 'owner-check-'));
const names = ['nxvm', 'mynes', 'myob300'];
const inputs = names.map(name => [name, { name, command: [process.execPath],
    properties: [{ name: 'LABELS', value: [name, 'unit'] }] }]);
const registrations = new Map([[id, new Map(inputs)]]);
const requests = partition(names.map(name => ({ name, id, group: 'unit' })), registrations);

async function check() {
    assert.deepEqual(requests.map(r => r.owner), names);
    const active = new Set();
    await schedule(requests, 4, async row => {
        assert(!active.has(row.id));
        active.add(row.id);
        await new Promise(resolve => setImmediate(resolve));
        active.delete(row.id);
    });
    const carts = ['NROM', 'MMC1', 'UXROM', 'MMC3'].map(n => 'mynes.integration/' + n);
    const graphs = new Map(['x64-default', 'x86-default'].map(tree => [tree,
        new Map(carts.map(name => [name, { name, command: [process.execPath],
            properties: [{ name: 'LABELS', value: ['mynes', 'integration'] }] }]))]));
    const roms = partition([...graphs.keys()].flatMap(id =>
        carts.map(name => ({ id, name, group: 'integration' }))), graphs);
    let slots = 0;
    await schedule(roms, 4, async row => {
        assert.equal(row.jobs, 2);
        assert.deepEqual(row.locks, ['tree:' + row.id]);
        slots += row.jobs;
        await new Promise(resolve => setImmediate(resolve));
        assert.equal(slots, 4);
    });
    await schedule(roms.slice(0, 1), 4, async row => assert.equal(row.jobs, 4));
    const media = 'integration.vm-control-lifecycle-smoke';
    const window = 'nxvm.integration/window';
    const cases = [media, window];
    const plan = new Map([[id, new Map(cases.map(name => [name, { name, command: [process.execPath],
        properties: [{ name: 'LABELS', value: ['nxvm', 'integration'] }] }]))]]);
    const lanes = partition(cases.map(name => ({ id, name, group: 'integration' })), plan);
    await schedule(lanes, 4, async row => {
        assert.deepEqual(row.expected, [row.expected[0]]);
        assert(row.locks.includes('pc-media'));
        assert.equal(row.locks.includes('desktop'), row.expected[0] === window);
    });
    const firmware = 'mypc110.integration/real-firmware-resume-boot-handoff';
    const desktop = 'mypc110.integration/desktop';
    const pc = [firmware, desktop].map(name => [name, { name, command: [process.execPath],
        properties: [{ name: 'LABELS', value: ['mypc110', 'integration'] }] }]);
    const batches = partition(pc.map(([name]) => ({ id, name, group: 'integration' })),
        new Map([[id, new Map(pc)]]));
    assert.equal(batches.length, 2);
    await schedule(batches, 4, async row => {
        if (row.expected.includes(firmware)) {
            assert.equal(row.jobs, 1);
            assert.deepEqual(row.locks, ['tree:' + id, 'pc110-firmware']);
        } else {
            assert(row.locks.includes('desktop') && row.locks.includes('whp'));
        }
    });
    const [pass, fail] = requests;
    const start = (dir, source) => session(dir, source, 'published', requests, registrations, 4, []);
    const base = path.join(root, pass.task);
    process.env.CODEX_TOOL_CALL_ID = 'first';
    const first = start(root);
    fs.writeFileSync(base + '.txt', 'nxvm\n');
    fs.writeFileSync(base + '.log', '1/1 Test #1: nxvm ... Passed 0.1 sec\n100% tests passed out of 1\n');
    fs.writeFileSync(base + '.xml', '<testsuite tests="1" failures="0" disabled="0" skipped="0" >' +
        '<testcase name="nxvm" time="0.1" status="run"></testcase></testsuite>');
    fs.writeFileSync(base + '.json', JSON.stringify({ name: pass.task, rc: 0,
        sha256: hash(base + '.log'), junit: hash(base + '.xml') }));
    first.done(pass);
    first.save();
    const resume = () => start(fs.mkdtempSync(path.join(root, 'next-')), root);
    process.env.CODEX_TOOL_CALL_ID = 'new';
    const next = resume();
    assert(!next.needs(pass) && next.needs(fail));
    process.env.NXVM_FIXTURE_MODE = 'changed';
    assert(resume().needs(pass));
    delete process.env.NXVM_FIXTURE_MODE;
    inputs[0][1].command.push('changed');
    assert(resume().needs(pass));
    inputs[0][1].command.pop();
    fs.appendFileSync(base + '.log', 'tampered');
    assert(resume().needs(pass));
}

check().finally(() => fs.rmSync(root, { recursive: true }));
