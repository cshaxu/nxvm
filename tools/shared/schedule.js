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
        if (id.endsWith('-default') || id.endsWith('-common'))
            jobs = Math.min(slots, 2);
    } else if (group === 'integration') {
        if (['lib', 'myraidenii', 'mynes', 'myob300', 'mypc110', 'nxvm', 'runos'].includes(owner))
            locks.push('desktop');
        if (['x86-core-whp', 'x86-nxvm', 'nxvm', 'myob300', 'mypc110', 'runos'].includes(owner))
            locks.push('whp');
        if (['my5160', 'my5170', 'mydeskpro386', 'nxvm'].includes(owner))
            locks.push('pc-media');
        if (['nxvm', 'mynes'].includes(owner)) jobs = Math.min(slots, 2);
    }
    return { ...request, jobs, locks };
}

async function schedule(requests, slots, execute) {
    const queue = requests.map(row => budget(row, slots));
    const running = new Map();
    const locks = new Set();
    let available = slots;
    let failure;
    while (queue.length || running.size) {
        const index = queue.findIndex(r => r.jobs <= available && r.locks.every(k => !locks.has(k)));
        if (!failure && index >= 0) {
            const [row] = queue.splice(index, 1);
            available -= row.jobs;
            for (const key of row.locks) locks.add(key);
            const done = Promise.resolve().then(() => execute(row)).catch(error => {
                failure ??= error;
            }).then(() => {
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
