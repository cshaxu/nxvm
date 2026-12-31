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
    // A pair of two-job child builds can otherwise saturate four slots.
    if (name === 'kvm.session/frontend_link' || name === 'ibmpc-product.consumer-link')
        locks.add('consumer:' + name);
    for (const key of test.properties.find(p => p.name === 'RESOURCE_LOCK')?.value || [])
        locks.add(key === 'native_desktop' ? 'desktop' : key);
    // The portable probes, NXVM private desktop helper and RunOS
    // use distinct CreateDesktop names. Only shared native UI needs a lease.
    if (/native-(window|console)-smoke|dll-nxvm-test-nxvm-runner-display-cadence/.test(name) ||
        name === 'myraidenii.integration/window') locks.add('desktop');
    if ((row.owner === 'lib' && /console/.test(name)) ||
        (row.owner === 'kvm' && /window|console/.test(name))) locks.add('desktop');
    if (row.owner === 'lib' && /audio|midi/.test(name)) locks.add('native_midi');
    if (name.includes('/real-firmware-')) locks.add('pc110-firmware');
    if (name.includes('dstn-cmos') || name.endsWith('/service-resume')) locks.add('pc110-cmos');
    if (name.startsWith('mynes.integration.')) locks.add(row.id + ':nes-work');
    if (name.includes('dll-5170-test-integration-ini-cmos-seed') || /session-ini-status|ibmpc-machine-test-backend-integration-product-ini-identity/.test(name))
        locks.add(row.id + ':ini');
    // Private owner sessions use their own desktop and overlay. Only
    // registrations sharing a writable profile need a profile lease.
    if (name.includes('dll-nxvm-test-diagnostic-linear-')) locks.add('linear-display');
    // RunOS pipe probes and service machines have private process state.
    if (row.owner === 'runos' || name.endsWith('/desktop') || name.endsWith('/window')) return [...locks].sort();
    if (row.owner === 'my5160' || row.owner === 'my5170') locks.add(row.owner + ':profile');
    if (test.properties.some(p => p.name === 'RUN_SERIAL' && p.value) && !locks.size)
        locks.add(row.id + ':' + row.owner + ':serial');
    return [...locks].sort();
}

const consumers = new Set(['kvm.session/frontend_link', 'emulator.consumer-link',
    'x86-debug.consumer-link', 'ibmpc-product.consumer-link']);

// Coalesce short independent probes in one CTest invocation. Never
// group a native interaction, a ROM session or a linked fixture here.
function laneKey(row, name, locks) {
    if (row.group === 'unit') {
        if (mutations.has(name) || consumers.has(name)) return name;
        if (name === 'x86-core-soft.test-types-boundary' || name === 'ibmpc-hardware.test-types-boundary')
            return name;
        return 'unit:' + locks.join(',');
    }
    if (row.group === 'integration' && !locks.length &&
        /^(runos\.(service|bar|memory|acpi|machine|soft|rom|cleanup\.)|mypc110\.integration\/(dstn-firmware|service-admission|product-composition|artifact-)|integration\.dll-nxvm-test-integration-dos-nxvm-(timer-firmware|dos-|fdc-read-track))/.test(name))
        return 'short';
    if (row.group === 'integration' && !locks.includes('desktop') &&
        (/^mynes\.integration\./.test(name) || /^x86-core-whp\.integration\//.test(name) ||
        /^integration\.dll-nxvm-test-integration-(dos|hdd)-nxvm-(debug-pause|unified-debug|cga-|no-media-video|ega-|mouse-driver|hdc-hdd|default-profile|full-pc|int13-|ata-pio)/.test(name)))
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
            const size = key === 'dependent' ? names.length : 48;
            // Neighboring CPU vectors and board probes have correlated costs.
            // Distribute independent cases across the same number of leases.
            const count = Math.ceil(names.length / size);
            const spread = count > 1 && key === 'unit:' &&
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
function priority(row) {
    if (row.locks.includes('cmake-mutations')) return 6;
    if (row.owner === 'repository' && row.group === 'unit') return 5;
    if (row.group === 'checks') return 4;
    // Release both widths before the long profile and guest chains queue up.
    if (row.group === 'unit' && ['mypc110', 'myob300', 'my5160', 'my5170', 'runos'].includes(row.owner)) return 5;
    if (row.group === 'unit' && (row.expected.includes('ibmpc-product.consumer-link') ||
        row.expected.includes('lib.test-registration') || row.expected.includes('kvm.corpus-selftest'))) return 4;
    if (row.group === 'unit' && (consumers.has(row.expected[0]) || row.locks.includes('desktop') ||
        row.expected.includes('emulator.corpus') || row.expected.includes('x86-debug.corpus'))) return 3;
    if (row.group === 'unit') return row.owner === 'x86-core-soft' || row.owner === 'ibmpc-hardware' ? 2 : 1;
    const name = row.expected[0];
    if (name.endsWith('/desktop') || row.locks.includes('pc110-firmware')) return 7;
    if (/\/setup|boot-matrix|guest-sp2|mynes\.integration\//.test(name)) return 6;
    return row.locks.includes('desktop') ? 5 : 3;
}

async function schedule(requests, slots, execute) {
    const queue = [...requests].sort((a, b) => priority(b) - priority(a));
    // Build propagation does not imply test data flow. Keep the owner's
    // own unit gate and repository prerequisites. CTest handles linked
    // producers in a single lease, including CPU timing reports.
    const units = new Set(queue.filter(r => r.group === 'unit'));
    const ready = r => r.group !== 'integration' ||
        ![...units].some(u => u.owner === 'repository' || u.owner === r.owner ||
            (r.owner === 'platform' && r.expected.some(name => name.startsWith(u.owner + '.'))));
    const running = new Map();
    const locks = new Set();
    // The slot isolation regression deliberately launches two children.
    const weight = r => r.expected.includes('repository.coverage') ||
        r.locks.some(k => k.startsWith('consumer:')) ? Math.min(2, slots) : 1;
    const free = Array.from({ length: slots }, (_, slot) => slot);
    let failure;
    while (queue.length || running.size) {
        const index = queue.findIndex(r => weight(r) <= free.length && r.locks.every(k => !locks.has(k)) && ready(r));
        if (!failure && running.size < slots && index >= 0) {
            const [row] = queue.splice(index, 1);
            for (const key of row.locks) locks.add(key);
            // Share spare slots across runnable queues. The supervisor
            // retains the complete lease until CTest exits.
            const peers = row.capacity ? queue.filter(r => ready(r) && r.locks.every(k => !locks.has(k))).length : 0;
            const jobs = Math.min(row.capacity || 1, Math.ceil(free.length / (1 + peers)));
            const reserved = free.splice(0, Math.max(jobs, weight(row)));
            const slot = reserved[0];
            const done = Promise.resolve().then(() => execute({ ...row, jobs, slot })).catch(error => {
                failure ??= error;
            }).then(() => {
                free.push(...reserved);
                free.sort((a, b) => a - b);
                units.delete(row);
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
