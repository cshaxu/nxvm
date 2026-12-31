'use strict';

const { independent, mutations } = require('./owners.js');

// CTest owns ordering within a suite. Keep consumers and producers of
// generated timing results in the same invocation.
function resources(row, test) {
    const name = test.name;
    const locks = new Set();
    // These two child-process loops overlapped almost to the Emulator
    // deadline in S12. Start them early and avoid stacking them.
    if (name === 'lib.types-layout-selftest' || name === 'emulator.verifier-negative')
        locks.add('cmake-mutations');
    for (const key of test.properties.find(p => p.name === 'RESOURCE_LOCK')?.value || [])
        locks.add(key === 'native_desktop' ? 'desktop' : key);
    // Portable probes address their own child on a per-process desktop.
    // Keep one writer per machine and serialize the remaining modal probes.
    if (name === 'mypc110.integration/desktop' || name === 'myob300.integration/desktop')
        locks.add(row.owner + ':lifecycle');
    else if (/\.integration\/(desktop|window|kvm_window_modal)$/.test(name) ||
        /^runos\.guest-(native|sp2)$/.test(name)) locks.add('window-lifecycle');
    if (/native-(window|console)-smoke|app-default-test-nxvm-runner-display-cadence/.test(name) ||
        name === 'myraidenii.integration/window') locks.add('desktop');
    // KVM units use fixtures. Their real native drivers declare RESOURCE_LOCK.
    if (row.owner === 'lib' && /console/.test(name)) locks.add('desktop');
    if (row.owner === 'lib' && /audio|midi/.test(name)) locks.add('native_midi');
    if (name.includes('/real-firmware-')) locks.add('pc110-firmware');
    if (name.includes('dstn-cmos') || name.endsWith('/service-resume')) locks.add('pc110-cmos');
    if (name.startsWith('mynes.integration.')) locks.add(row.id + ':nes-work');
    // Private owner sessions use their own desktop and overlay. Only
    // registrations sharing a writable profile need a profile lease.
    if (name.includes('app-default-test-diagnostic-linear-')) locks.add('linear-display');
    // RunOS pipe probes and service machines have private process state.
    if (row.owner === 'runos' || name.endsWith('/desktop') || name.endsWith('/window')) return [...locks].sort();
    if (row.owner === 'my5160' || row.owner === 'my5170') locks.add(row.owner + ':profile');
    else if (/session-ini-status|ibmpc-machine-test-backend-integration-product-ini-identity/.test(name))
        locks.add(row.id + ':ini');
    if (test.properties.some(p => p.name === 'RUN_SERIAL' && p.value) && !locks.size)
        locks.add(row.id + ':' + row.owner + ':serial');
    return [...locks].sort();
}

// Coalesce short independent probes in one CTest invocation. Never
// group a native interaction, a ROM session or a linked fixture here.
function laneKey(row, name, locks) {
    if (row.group === 'unit' && row.owner !== 'repository') {
        if (mutations.has(name)) return name;
        if (name === 'x86-core-soft.test-types-boundary' || name === 'ibmpc-hardware.test-types-boundary')
            return name;
        return 'unit:' + locks.join(',');
    }
    if (row.group === 'integration' && !locks.length &&
        /^(runos\.(service|bar|memory|acpi|machine|soft|rom|cleanup\.)|mypc110\.integration\/(dstn-firmware|service-admission|product-composition|artifact-)|integration\.app-default-test-integration-dos-nxvm-(timer-firmware|dos-|fdc-read-track))/.test(name))
        return 'short';
    if (row.group === 'integration' && !locks.includes('desktop') &&
        (/^mynes\.integration\./.test(name) || /^x86-core-whp\.integration\//.test(name) ||
        /^integration\.app-default-test-integration-(dos|hdd)-nxvm-(debug-pause|unified-debug|cga-|no-media-video|ega-|mouse-driver|hdc-hdd|default-profile|full-pc|int13-|ata-pio)/.test(name)))
        return 'short:' + locks.join(',');
    return name;
}

function split(requests, registrations, isolated = false) {
    return requests.flatMap(row => {
        const tests = registrations.get(row.id);
        const linked = new Set();
        for (const name of row.expected) {
            const dep = tests.get(name).properties.find(p => p.name === 'DEPENDS');
            if (dep) for (const member of [name, ...dep.value]) linked.add(member);
        }
        const lanes = new Map();
        for (const name of row.expected) {
            const test = tests.get(name);
            const locks = resources(row, test);
            // A single App can delegate its independent integrations to
            // one CTest queue. Shared qualification needs smaller leases.
            const together = isolated && row.group === 'integration' && !locks.length &&
                !test.properties.some(p => /^(FIXTURES_|RESOURCE_|PROCESSORS|RUN_SERIAL)/.test(p.name));
            const key = linked.has(name) ? 'dependent' : together ? 'independent' : laneKey(row, name, locks);
            if (!lanes.has(key)) lanes.set(key, []);
            lanes.get(key).push(name);
        }
        const parts = [];
        for (const [key, names] of lanes) {
            // Keep a long standalone L0 lane from occupying one worker
            // after the short probes finish. Never split linked cases.
            const balance = key === 'unit:' && row.id.endsWith('-common.' + row.owner) &&
                (row.owner === 'lib' || row.owner === 'kvm') && names.length > 20 &&
                independent({ ...row, expected: names }, tests);
            const size = key === 'dependent' ? names.length : balance ? 20 : 48;
            // Neighboring CPU vectors and board probes have correlated costs.
            // Distribute independent cases across the same number of leases.
            const count = Math.ceil(names.length / size);
            const spread = balance || count > 1 && key === 'unit:' &&
                (row.owner === 'x86-core-soft' || row.owner === 'ibmpc-hardware') &&
                independent({ ...row, expected: names }, tests);
            const batches = Array.from({ length: count }, () => []);
            names.forEach((name, i) => batches[spread ? i % count : Math.floor(i / size)].push(name));
            for (const expected of batches) {
                const locks = [...new Set(expected.flatMap(n => resources(row, tests.get(n))))];
                const covers = row.covers.filter(c => expected.includes(c.name));
                const purposes = Object.fromEntries(expected.map(n => [n, row.purposes[n]]));
                const task = row.task + '-' + parts.length;
                const part = { ...row, expected, covers, purposes, locks, task };
                if (independent(part, tests)) part.capacity = expected.length;
                parts.push(part);
            }
        }
        return parts;
    });
}

// Prioritize long native probes as soon as their supplying units finish.
// A slot returns after each case or bounded suite, including on failure.
function priority(row, suppliers) {
    // A two-slot isolation check can starve once every slot has a
    // single-job successor. Admit it before filling the first wave.
    if (row.expected.includes('repository.coverage')) return 9;
    if (row.owner === 'mypc110' || row.owner === 'myob300') {
        if (row.group === 'unit') return 9;
        if (row.expected[0].endsWith('/desktop')) return 10;
    }
    if (row.budget) return 8;
    if (row.locks.includes('cmake-mutations')) return 6;
    if (row.group === 'gate') return 4;
    if (row.group === 'unit') {
        if (row.owner === 'repository') return 7;
        if (['my5160', 'my5170', 'runos'].includes(row.owner)) return 6;
        if (suppliers.has(row.owner)) return 5;
        if (row.owner === 'x86-core-soft' || row.owner === 'ibmpc-hardware')
            return row.capacity > 1 ? 3.5 : 2;
        return 1;
    }
    const name = row.expected[0];
    if (name.endsWith('/desktop') || row.locks.includes('pc110-firmware')) return 7;
    if (/\/setup|boot-matrix|guest-sp2|mynes\.integration\//.test(name)) return 6;
    return row.locks.includes('desktop') ? 5 : 3;
}

async function schedule(requests, slots, execute) {
    // Gate integrations on all selected widths of their actual suppliers.
    const pending = new Map();
    const suppliers = new Set();
    const queue = requests.map(row => {
        const needs = [];
        // These Git simulations operate solely inside disposable repositories.
        // They still block acceptance, but supply no runtime fixture.
        const prerequisite = row.group === 'unit' && !(row.owner === 'repository' &&
            row.expected.every(name => name === 'repository.handoff' || name === 'repository.impact'));
        if (prerequisite) pending.set(row.owner, (pending.get(row.owner) || 0) + 1);
        if (row.group === 'integration') {
            needs.push('repository', row.owner);
            if (row.owner === 'platform')
                for (const name of row.expected) needs.push(name.split('.')[0]);
            for (const owner of needs) suppliers.add(owner);
        }
        // The slot isolation regression deliberately launches two children.
        const weight = row.budget || (row.expected.includes('repository.coverage') ? 2 : 1);
        return { row, needs, prerequisite, weight: Math.min(slots, weight) };
    });
    for (const item of queue) item.rank = priority(item.row, suppliers);
    queue.sort((a, b) => b.rank - a.rank);
    const running = new Map();
    const locks = new Set();
    const ready = item => item.needs.every(owner => !pending.get(owner)) &&
        item.row.locks.every(key => !locks.has(key));
    const free = Array.from({ length: slots }, (_, slot) => slot);
    let failure;
    while (queue.length || running.size) {
        const index = failure || !free.length ? -1 : queue.findIndex(item => item.weight <= free.length && ready(item));
        if (index >= 0) {
            const [{ row, weight, prerequisite }] = queue.splice(index, 1);
            for (const key of row.locks) locks.add(key);
            // Share spare slots across runnable queues. The supervisor
            // retains the complete lease until CTest exits.
            const peers = row.capacity ? queue.filter(ready).length : 0;
            const jobs = row.budget ? weight : Math.min(row.capacity || 1, Math.ceil(free.length / (1 + peers)));
            const reserved = free.splice(0, Math.max(jobs, weight));
            const slot = reserved[0];
            const done = Promise.resolve().then(() => execute({ ...row, jobs, slot })).catch(error => {
                failure ??= error;
            }).then(() => {
                free.push(...reserved);
                free.sort((a, b) => a - b);
                if (prerequisite) pending.set(row.owner, pending.get(row.owner) - 1);
                for (const key of row.locks) locks.delete(key);
                running.delete(row.task);
            });
            running.set(row.task, done);
        } else if (running.size) await Promise.race(running.values());
        else break;
    }
    if (failure) throw failure;
}

module.exports = { split, schedule };
