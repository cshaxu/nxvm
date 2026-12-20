const assert = require('node:assert/strict')
const { setTimeout: delay } = require('node:timers/promises')
const exercise = require('./post.cjs')
const prepare = require('./dos-com.cjs')

const { target } = prepare(process.argv[2], process.argv[3], 'qualify')
exercise(target, async ({ start, send, expect, exit }) => {
    const result = {}
    async function command(key, pattern) {
        const epoch = performance.now()
        send(key)
        await expect(pattern)
        return performance.now() - epoch
    }
    async function boot() {
        await expect(/^\[VGA\] Enter new date/)
        send('')
        await expect(/^\[VGA\] Enter new time/)
        send('')
        await expect(/^\[VGA\] C>$/)
    }
    async function pause(label, halted) {
        const epoch = performance.now()
        send('p')
        const state = await expect(/^Paused .*halted=(\d)/)
        result[label] = performance.now() - epoch
        if (halted) assert.equal(state[1], '1')
        const clock = await expect(/^Guest ([\d.]+) s .*Active host ([\d.]+) s/)
        const cpu = await expect(/^Host CPU ([\d.]+)%/)
        return { guest: +clock[1], host: +clock[2], cpu: +cpu[1] }
    }
    await boot()
    result.prompt = performance.now() - start
    result.work = await command(':g', /^\[VGA\] CHECKED BUSY/)
    await delay(500)
    result.running = await pause('pauseBusy', false)
    result.resume = await command('r', /^Running/)
    result.key = await command('a', /^\[VGA\] MASKED HLT/)
    const before = await pause('pauseMasked', true)
    await command('r', /^Running/)
    await delay(1000)
    result.idle = await pause('pauseIdle', true)
    const after = result.idle
    assert(after.host - before.host > 0.9)
    result.idlePercent = (after.cpu * after.host - before.cpu * before.host) /
        (after.host - before.host)
    await command('r', /^Running/)
    const epoch = performance.now()
    result.reset = await command('b', /^Reset /)
    send('r')
    await boot()
    result.reboot = performance.now() - epoch
    result.readback = await command(':dir runos7.bin', /RUNOS7 +BIN +16,?384/)
    const quit = performance.now()
    send('q')
    await expect(/^Stopped /)
    assert.equal(await exit, 0)
    result.quit = performance.now() - quit
    console.log('Qualification', JSON.stringify(result))
    for (const key of ['prompt', 'work', 'reboot', 'readback']) assert(result[key] < 10000, key)
    for (const key of ['pauseBusy', 'resume', 'key', 'pauseMasked', 'pauseIdle', 'reset', 'quit'])
        assert(result[key] < 1000, key)
}).catch(error => {
    console.error(error)
    process.exitCode = 1
})
