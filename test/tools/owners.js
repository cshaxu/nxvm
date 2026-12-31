'use strict';

const assert = require('node:assert/strict');
const { partition } = require('../../tools/shared/owners.js');
const { schedule } = require('../../tools/shared/schedule.js');
const { session } = require('../../tools/shared/recovery.js');
const { hash } = require('../../tools/shared/publication.js');
const fs = require('node:fs');
const path = require('node:path');
const id = 'x64-default';
const root = require('../../tools/shared/workspace.js').fixture('owner-check');
const names = ['nxvm', 'mynes', 'myob300'];
const inputs = names.map(name => [name, { name, command: [process.execPath],
    properties: [{ name: 'LABELS', value: [name, 'unit'] }] }]);
const registrations = new Map([[id, new Map(inputs)]]);
const requests = partition(names.map(name => ({ name, id, group: 'unit' })), registrations);

function checkEquivalence() {
    const source = 'ibmpc-product.corpus';
    const probe = 'ibmpc-product.corpus-negative';
    const selected = [];
    const graphs = new Map(['x64-default', 'x86-default', 'x64-ibmpc-product'].map(id => {
        const cwd = root + '/' + id;
        const properties = [{ name: 'LABELS', value: ['ibmpc-product', 'unit'] },
            { name: 'WORKING_DIRECTORY', value: cwd }];
        const input = '-DCORPUS_ROOT=' + root + (id === 'x64-ibmpc-product' ? '/package' : '/src');
        selected.push({ id, group: 'unit', name: source }, { id, group: 'unit', name: probe });
        return [id, new Map([
            [source, { name: source, properties, command: ['cmake', input, '-P', root + '/verify.cmake'] }],
            [probe, { name: probe, properties, command: ['cmake', input,
                '-DPROBE_ROOT=' + cwd + '/corpus-negative', '-P', root + '/negative.cmake'] }]
        ])];
    }));
    const plan = partition(selected, graphs);
    assert.deepEqual(plan.map(t => t.id), ['x64-default', 'x64-ibmpc-product']);
    assert.deepEqual(plan[0].covers, selected.slice(2, 4));
    assert.deepEqual(plan[1].expected, [source, probe]);
}

function checkSharedBoundaries() {
    const name = 'repository.shared-boundaries';
    const selected = ['x64-default.repository', 'x86-default.repository'].map(id => ({ id, name, group: 'gate' }));
    const plans = new Map(selected.map(({ id }) => {
        const cwd = root + '/' + id;
        const properties = [{ name: 'LABELS', value: ['gate', 'repository'] },
            { name: 'WORKING_DIRECTORY', value: cwd }];
        const command = ['cmake', '-DTEST_WORK_DIR=' + cwd + '/shared-boundaries', '-P', 'shared_boundaries.cmake'];
        return [id, new Map([[name, { name, properties, command }]])];
    }));
    assert.deepEqual(partition(selected, plans)[0].covers, selected.slice(1));
    plans.get(selected[1].id).get(name).command.push('changed');
    assert.equal(partition(selected, plans).length, 2);
}

function checkGenerated() {
    for (const name of ['kvm.corpus', 'kvm.test-boundaries', 'kvm.corpus-selftest', 'kvm.test-boundaries-selftest']) {
        const selected = ['x64-default.kvm', 'x86-default.kvm'].map(id => ({ id, name, group: 'unit' }));
        const graphs = new Map(selected.map(({ id }) => {
            const cwd = root + '/' + id;
            const command = ['cmake', '-DKVM_ROOT=' + root];
            if (name.endsWith('-selftest')) command.push('-DTEST_WORK_DIR=' + cwd);
            command.push('-P', root + '/verify.cmake');
            const properties = [{ name: 'LABELS', value: ['kvm', 'unit'] }, { name: 'WORKING_DIRECTORY', value: cwd }];
            return [id, new Map([[name, { name, properties, command }]])];
        }));
        assert.deepEqual(partition(selected, graphs)[0].covers, selected.slice(1));
        graphs.get(selected[1].id).get(name).command[1] += '/different';
        assert.equal(partition(selected, graphs).length, 2);
    }
    const name = 'kvm.naming-forbidden';
    const selected = ['x64-default.kvm', 'x86-default.kvm'].map(id => ({ id, name, group: 'unit' }));
    const files = [];
    const graphs = new Map(selected.map(({ id }) => {
        const cwd = root + '/negative/' + id;
        const work = cwd + '/fixtures/naming';
        fs.mkdirSync(work, { recursive: true });
        files.push(work + '/input.h');
        fs.writeFileSync(files.at(-1), 'original');
        const command = ['cmake', '-DKVM_NAMING_ROOT=' + work, '-P', 'verify.cmake'];
        const properties = [{ name: 'LABELS', value: ['kvm', 'unit'] }, { name: 'WORKING_DIRECTORY', value: cwd }];
        return [id, new Map([[name, { name, properties, command }]])];
    }));
    assert.equal(partition(selected, graphs).length, 1);
    fs.writeFileSync(files[1], 'changed');
    assert.equal(partition(selected, graphs).length, 2);
}

// Both fixed boot matrices and individual observers use the PC media lane.
{
    const graph = 'x64-default.nxvm';
    const media = ['integration.vm-profile-floppy-boot-matrix.example.ini',
        'integration.app-default-test-integration-dos-nxvm-dos-prompt'];
    const linear = 'integration.app-default-test-diagnostic-linear-hardware';
    const cases = [...media, linear];
    const tests = new Map(cases.map(name => [name, { name, command: ['example'],
        properties: [{ name: 'LABELS', value: ['integration', 'app-default'] }] }]));
    const rows = partition(cases.map(name => ({ id: graph, name, group: 'integration' })),
        new Map([[graph, tests]]));
    assert.deepEqual(rows.find(row => row.task.endsWith('-media')).expected, media);
    assert.deepEqual(rows.find(row => !row.task.endsWith('-media')).expected, [linear]);
}

function checkNative() {
    const name = 'lib.types/example';
    const ids = ['x64-default.lib', 'x86-default.lib'];
    const selected = ids.map(id => ({ id, group: 'unit', name }));
    const graphs = new Map(ids.map(id => {
        const dir = path.join(root, id);
        fs.mkdirSync(dir);
        const exe = path.join(dir, 'lib-test-example.exe');
        fs.writeFileSync(exe, 'same');
        const properties = [{ name: 'LABELS', value: ['lib', 'unit'] },
            { name: 'WORKING_DIRECTORY', value: path.join(dir, 'test', 'lib-test-example') }];
        return [id, new Map([[name, { name, command: [exe], properties }]])];
    }));
    const plan = () => partition(selected, graphs);
    assert.deepEqual(plan().map(row => row.covers), [[], []]);
}

async function check() {
    checkNative();
    checkSharedBoundaries();
    checkGenerated();
    checkEquivalence();
    assert.deepEqual(requests.map(r => r.owner), names);
    const { split } = require('../../tools/shared/schedule.js');
    const tests = ['runos.guest-dos', 'runos.guest-pci', 'runos.rom', 'runos.control'];
    const graph = 'x64-runos';
    const plan = new Map([[graph, new Map(tests.map(name => [name, {
        name, command: [process.execPath], properties: [{ name: 'LABELS', value: ['runos'] }]
    }]))]]);
    const work = split(partition(tests.map(name => ({ id: graph, name, group: 'integration' })), plan), plan);
    assert.equal(work.length, 4);
    const isolated = split(partition(tests.map(name => ({ id: graph, name, group: 'integration' })), plan), plan, true);
    assert.deepEqual(isolated.map(r => r.expected), [tests]);
    await schedule(isolated, 3, row => assert.equal(row.jobs, 3));
    const pair = [isolated[0], { ...isolated[0], task: 'other-width' }];
    await schedule(pair, 4, row => assert.equal(row.jobs, 2));
    const gate = { ...work[0], group: 'unit', task: 'app-unit' };
    const component = { ...gate, owner: 'x86-core-soft', task: 'component' };
    for (const owner of ['my5160', 'my5170', 'runos', 'nxvm', 'mynes']) {
        const order = [];
        const unit = { ...gate, owner };
        const guest = { ...work[0], owner };
        await schedule([component, guest, unit], 1, row => order.push(row.task));
        assert.deepEqual(order, [unit.task, guest.task, component.task]);
    }
    const events = [];
    await schedule([gate, component, work[0]], 2, async row => {
        if (row.task === component.task)
            await new Promise(resolve => setImmediate(resolve));
        events.push(row.task);
    });
    assert.deepEqual(events, [gate.task, work[0].task, component.task]);
    const desktop = { ...work[0], owner: 'platform', task: 'display', expected: ['kvm.integration/kvm_frontend'] };
    const suppliers = ['kvm', 'kvm', 'repository'].map((owner, i) => ({ ...gate, owner, task: 'gate-' + i }));
    let remaining = suppliers.length;
    await schedule([desktop, ...suppliers], 8, async row => {
        if (row.task === desktop.task) assert.equal(remaining, 0);
        else {
            await new Promise(resolve => setImmediate(resolve));
            --remaining;
        }
    });
    for (const owner of ['x86-core-soft', 'ibmpc-hardware']) {
        const scan = owner + '.test-types-boundary';
        const vectors = Array.from({ length: 97 }, (_, i) => owner + '.vector-' + i);
        const expected = [...vectors, scan];
        const cases = new Map(expected.map(name => [name, { name, properties: [] }]));
        const chunks = () => split([{ id, owner, expected, group: 'unit', covers: [], purposes: {}, task: owner }],
            new Map([[id, cases]])).map(row => row.expected);
        assert.deepEqual(chunks().map(part => part.length), [33, 32, 32, 1]);
        assert.deepEqual(chunks().flat().sort(), [...expected].sort());
        assert.deepEqual(chunks()[0].slice(0, 3), [vectors[0], vectors[3], vectors[6]]);
        cases.get(scan).properties.push({ name: 'DEPENDS', value: [vectors[0]] });
        assert(chunks().some(part => part.includes(scan) && part.includes(vectors[0])));
    }
    const probes = ['x86-core-whp.integration/executor', 'x86-core-whp.integration/machine'];
    const rows = [{ id, expected: probes, group: 'integration', covers: [], purposes: {}, task: 'whp' }];
    const cases = new Map(probes.map(name => [name, { name, properties: [] }]));
    const slices = () => split(rows, new Map([[id, cases]]));
    assert.deepEqual(slices().map(t => t.expected), [probes]);
    cases.get(probes[1]).properties.push({ name: 'RESOURCE_LOCK', value: ['native_desktop'] });
    assert.equal(slices().length, 2);
    const resource = (owner, name, properties = []) => {
        cases.set(name, { name, properties });
        return split([{ ...rows[0], owner, expected: [name] }], new Map([[id, cases]]))[0].locks;
    };
    for (const [owner, name] of [['runos', 'runos.guest-native'], ['runos', 'runos.guest-sp2'],
        ['nxvm', 'nxvm-whp.integration/window'],
        ['platform', 'kvm.integration/kvm_window_modal']])
        assert(resource(owner, name).includes('window-lifecycle'));
    const portable = ['mypc110', 'myob300'].map(owner => {
        const name = owner + '.integration/desktop';
        const locks = resource(owner, name);
        assert.deepEqual(locks, [owner + ':lifecycle']);
        return { ...desktop, owner, expected: [name], locks, task: owner };
    });
    const simulation = { ...gate, owner: 'repository', expected: ['repository.impact'] };
    const activeOwners = new Set();
    await assert.rejects(schedule([...portable, simulation], 3, async row => {
        activeOwners.add(row.owner);
        await new Promise(resolve => setImmediate(resolve));
        assert.equal(activeOwners.size, 3);
        if (row.owner === 'repository') throw Error('simulation failure');
    }), /simulation failure/);
    let finished = false;
    await schedule([simulation, ...portable], 1, row => {
        if (row.owner === 'repository') finished = true;
        else assert(!finished);
    });
    assert(finished);
    const fixture = 'kvm.window/geometry';
    assert.deepEqual(resource('kvm', fixture), []);
    assert.deepEqual(resource('kvm', fixture, cases.get(probes[1]).properties), ['desktop']);
    const ini = 'integration.session-ini-status-smoke';
    assert.deepEqual(resource('my5170', ini), ['my5170:profile']);
    assert.deepEqual(resource('nxvm', ini), [id + ':ini']);
    const mutations = ['lib.types-layout-selftest', 'emulator.verifier-negative'];
    const probesByOwner = mutations.map(n => ({ ...rows[0], expected: [n], group: 'unit', owner: n.split('.')[0], task: n }));
    for (const name of mutations) cases.set(name, { name, properties: [] });
    const heavy = split(probesByOwner, new Map([[id, cases]]));
    assert(heavy.every(row => row.locks.includes('cmake-mutations')));
    let mutating = false;
    await schedule(heavy, 4, async () => {
        assert(!mutating);
        mutating = true;
        await new Promise(resolve => setImmediate(resolve));
        mutating = false;
    });
    const occupied = new Set();
    let active = 0, peak = 0;
    await schedule(work, 4, async row => {
        assert.equal(row.jobs, 1);
        assert.deepEqual(row.locks, []);
        assert(!occupied.has(row.slot));
        occupied.add(row.slot);
        peak = Math.max(peak, ++active);
        await new Promise(resolve => setImmediate(resolve));
        --active;
        occupied.delete(row.slot);
    });
    assert.equal(peak, 4);
    peak = 0;
    await schedule(work.map(t => ({ ...t, locks: ['desktop'] })), 4, async () => {
        assert.equal(++active, 1);
        await new Promise(resolve => setImmediate(resolve));
        --active;
    });
    const sameTree = split(requests, registrations);
    const gated = { ...sameTree[0], group: 'gate', task: 'governance' };
    const audit = { ...gated, task: 'x64-gates', budget: 2, expected: [] };
    const guestRows = [...work, ...work.map(row => ({ ...row, task: row.task + '-peer' }))];
    await schedule([...guestRows, audit], 8, async row => {
        if (row.task === audit.task) {
            assert.equal(active, 0);
            assert.equal(row.jobs, 2);
        }
        active += row.jobs;
        peak = Math.max(peak, active);
        await new Promise(resolve => setImmediate(resolve));
        active -= row.jobs;
    });
    assert.equal(peak, 8);
    peak = 0;
    await schedule([gated, ...sameTree], 4, async row => {
        peak = Math.max(peak, ++active);
        await new Promise(resolve => setImmediate(resolve));
        --active;
    });
    assert.equal(peak, 4);
    const nested = { ...gated, expected: ['repository.coverage'] };
    await schedule([nested, ...sameTree], 2, async row => {
        const cost = row.task === nested.task ? 2 : 1;
        active += cost;
        assert(active <= 2);
        await new Promise(resolve => setImmediate(resolve));
        active -= cost;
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
    let attempt = 0;
    const resume = () => {
        const dir = path.join(root, 'next-' + attempt++);
        fs.mkdirSync(dir);
        return start(dir, root);
    };
    process.env.CODEX_TOOL_CALL_ID = 'new';
    const next = resume();
    assert(!next.needs(pass) && next.needs(fail));
    process.env.NXVM_FIXTURE_MODE = 'changed';
    assert.throws(resume, /Continuation environment/);
    delete process.env.NXVM_FIXTURE_MODE;
    inputs[0][1].command.push('changed');
    assert(resume().needs(pass));
    inputs[0][1].command.pop();
    fs.appendFileSync(base + '.log', 'tampered');
    assert(resume().needs(pass));
}

require('./partial.js');
check().finally(() => fs.rmSync(root, { recursive: true }));
