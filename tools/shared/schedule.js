'use strict';

// One CTest writer per tree. Desktop probes share the native desktop,
// input and audio even across widths. Long hardware probes reserve WHP.
// Within a tree CTest enforces DEPENDS, RUN_SERIAL and RESOURCE_LOCK.
function budget(request, slots) {
    const { owner, group, id } = request;
    const locks = ['tree:' + id];
    let jobs = 1;
    if (group === 'unit') {
        if (['lib', 'emulator'].includes(owner)) locks.push('desktop');
        if (['x86-core-whp', 'runos'].includes(owner)) locks.push('whp');
        if (owner !== 'x86-core-soft' && (id.endsWith('-default') || id.endsWith('-common')))
            jobs = Math.min(slots, 2);
    } else if (group === 'integration') {
        // Private cartridge processes share no desktop or writable media.
        if (request.task.endsWith('-rom'))
            return { ...request, jobs: Math.min(slots, request.expected.length), locks };
        // PC110 firmware uses private Soft sessions, serialized across widths.
        if (request.task.endsWith('-firmware'))
            return { ...request, jobs: 1, locks: [...locks, 'pc110-firmware'] };
        if (request.task.endsWith('-media'))
            return { ...request, jobs: Math.min(slots, 2), locks: [...locks, 'pc-media'] };
        if (['lib', 'myraidenii', 'mynes', 'myob300', 'mypc110', 'nxvm', 'runos'].includes(owner))
            locks.push('desktop');
        if (['x86-core-whp', 'x86-nxvm', 'nxvm', 'myob300', 'mypc110', 'runos'].includes(owner))
            locks.push('whp');
        if (['my5160', 'my5170', 'mydeskpro386', 'nxvm'].includes(owner))
            locks.push('pc-media');
        if (['nxvm', 'mynes', 'mydeskpro386'].includes(owner)) jobs = Math.min(slots, 2);
    }
    return { ...request, jobs, locks };
}

async function schedule(requests, slots, execute) {
    // Start the critical path of the independent package graphs early.
    const priority = r => {
        if (r.group === 'unit') return Number(r.owner === 'x86-core-soft');
        if (r.group !== 'integration') return 0;
        if (r.task.endsWith('-rom')) return 2;
        return Number(r.owner === 'mypc110' || r.owner === 'myob300');
    };
    // Share slots across active ROM trees. A single tree can use the full budget.
    const carts = requests.filter(row => row.task.endsWith('-rom')).length;
    const queue = requests.map(row => budget(row, row.task.endsWith('-rom') ?
        Math.ceil(slots / carts) : slots)).sort((a, b) => priority(b) - priority(a));
    // A receiver waits for its own and its supplying components' units.
    // Independent Apps need not wait for unrelated package graphs.
    const { outward } = require('./layers.js');
    const units = new Map(queue.filter(r => r.group === 'unit').map(r =>
        [r.task, r.owner === 'repository' ? null : outward([r.owner])]));
    const ready = r => r.group !== 'integration' ||
        [...units.values()].every(owners => owners && !owners.includes(r.owner));
    const running = new Map();
    const locks = new Set();
    let available = slots;
    let failure;
    while (queue.length || running.size) {
        const index = queue.findIndex(r => r.jobs <= available && ready(r) && r.locks.every(k => !locks.has(k)));
        if (!failure && index >= 0) {
            const [row] = queue.splice(index, 1);
            available -= row.jobs;
            for (const key of row.locks) locks.add(key);
            const done = Promise.resolve().then(() => execute(row)).catch(error => {
                failure ??= error;
            }).then(() => {
                units.delete(row.task);
                available += row.jobs;
                for (const key of row.locks) locks.delete(key);
                running.delete(row.task);
            });
            running.set(row.task, done);
        } else if (running.size) await Promise.race(running.values());
        else break;
    }
    if (failure) throw failure;
}

module.exports = { budget, schedule };
