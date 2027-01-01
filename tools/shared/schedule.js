'use strict';

const { independent } = require('./owners.js');
const { policies } = require('./registrations');

// CTest locks and cross-graph leases refer to the same resources. A leading
// colon denotes a graph-local writable path. Profiles span graph roots.
function resources(row, test, policy) {
    const name = test.name;
    const locks = new Set();
    for (const key of test.properties.find(p => p.name === 'RESOURCE_LOCK')?.value || [])
        locks.add(key === 'native_desktop' ? 'desktop' : key);
    if (policy.lease) locks.add(row.owner + policy.lease);
    for (const [pattern, key] of policy.resources || [])
        if (pattern.test(name)) locks.add(key.startsWith(':') ? row.id + key : key);
    if (policy.privateDesktop && name.endsWith('/desktop')) locks.add(row.owner + ':lifecycle');
    else if (/\.integration\/(desktop|window)$/.test(name)) locks.add('window-lifecycle');
    if (!locks.size && !policy.privateSession && test.properties.some(p => p.name === 'RUN_SERIAL' && p.value))
        locks.add(row.id + ':' + row.owner + ':serial');
    return [...locks].sort();
}

// Never batch a desktop interaction, a ROM session or a linked fixture.
function laneKey(row, name, locks, policy) {
    if (row.group === 'unit' && row.owner !== 'repository') {
        if (policy.spread && name === row.owner + '.test-ownership') return name;
        return 'unit:' + locks.join(',');
    }
    if (row.group === 'integration') {
        if (!locks.length && policy.short?.test(name)) return 'short';
        if (!locks.includes('desktop') && policy.grouped?.test(name)) return 'short:' + locks.join(',');
    }
    return name;
}

function split(requests, registrations, isolated = false) {
    return requests.flatMap(row => {
        const tests = registrations.get(row.id);
        const policy = policies[row.owner] || {};
        const leases = new Map();
        const linked = new Set();
        for (const name of row.expected) {
            const test = tests.get(name);
            leases.set(name, resources(row, test, policy));
            const dep = test.properties.find(p => p.name === 'DEPENDS');
            if (dep) for (const member of [name, ...dep.value]) linked.add(member);
        }
        const lanes = new Map();
        for (const name of row.expected) {
            const test = tests.get(name);
            const locks = leases.get(name);
            // A single App can delegate its independent integrations to
            // one CTest queue. Shared qualification needs smaller leases.
            const together = isolated && row.group === 'integration' && !locks.length &&
                !test.properties.some(p => /^(FIXTURES_|RESOURCE_|PROCESSORS|RUN_SERIAL)/.test(p.name));
            const key = linked.has(name) ? 'dependent' : together ? 'independent' : laneKey(row, name, locks, policy);
            if (!lanes.has(key)) lanes.set(key, []);
            lanes.get(key).push(name);
        }
        const parts = [];
        for (const [key, names] of lanes) {
            // Keep a long standalone L0 lane from occupying one worker
            // after the short probes finish. Never split linked cases.
            const balance = key === 'unit:' && row.id.endsWith('-common.' + row.owner) &&
                policy.balanced && names.length > 20 &&
                independent({ ...row, expected: names }, tests);
            const size = key === 'dependent' ? names.length : balance ? 20 : 48;
            // Neighboring CPU vectors and board probes have correlated costs.
            // Distribute independent cases across the same number of leases.
            const count = Math.ceil(names.length / size);
            const spread = balance || count > 1 && key === 'unit:' &&
                policy.spread &&
                independent({ ...row, expected: names }, tests);
            const batches = Array.from({ length: count }, () => []);
            names.forEach((name, i) => batches[spread ? i % count : Math.floor(i / size)].push(name));
            for (const expected of batches) {
                const locks = [...new Set(expected.flatMap(n => leases.get(n)))];
                const covers = row.covers.filter(c => expected.includes(c.name));
                const task = row.task + '-' + parts.length;
                const part = { ...row, expected, covers, locks, task };
                if (independent(part, tests)) part.capacity = expected.length;
                parts.push(part);
            }
        }
        return parts;
    });
}

// Prioritize long native probes as soon as their supplying units finish.
// A slot returns after each case or bounded suite, including on failure.
function priority(row, suppliers, reserved) {
    const policy = policies[row.owner] || {};
    if (reserved) return 9;
    if (row.budget) return 8;
    if (row.group === 'gate') return 4;
    if (row.group === 'unit') {
        if (policy.unitPriority) return policy.unitPriority;
        if (suppliers.has(row.owner)) return 5;
        if (policy.spread) return row.capacity > 1 ? 3.5 : 2;
        return 1;
    }
    const name = row.expected[0];
    if (name.endsWith('/desktop')) return policy.privateDesktop ? 10 : 7;
    if (policy.long?.test(name)) return 7;
    if (policy.priority?.test(name)) return 6;
    return row.locks.includes('desktop') ? 5 : 3;
}

async function schedule(requests, slots, execute) {
    // Gate integrations on all selected widths of their actual suppliers.
    const pending = new Map();
    const suppliers = new Set();
    const queue = requests.map(row => {
        const needs = [];
        // Foundation simulations have private inputs. Only isolation and
        // supervisor checks must finish before starting integration work.
        const { blockers, slots: reservations } = policies[row.owner] || {};
        const prerequisite = row.group === 'unit' && (!blockers || row.expected.some(name => blockers.includes(name)));
        if (prerequisite) pending.set(row.owner, (pending.get(row.owner) || 0) + 1);
        if (row.group === 'integration') {
            needs.push('repository', row.owner);
            if (row.owner === 'platform')
                for (const name of row.expected) needs.push(name.split('.')[0]);
            for (const owner of needs) suppliers.add(owner);
        }
        const reserved = reservations && row.expected.find(name => reservations[name]);
        const weight = row.budget || (reserved ? reservations[reserved] : 1);
        return { row, needs, prerequisite, reserved, weight: Math.min(slots, weight) };
    });
    for (const item of queue) item.rank = priority(item.row, suppliers, item.reserved);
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
