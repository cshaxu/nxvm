const assert = require('node:assert/strict')
const exercise = require('./post.cjs')
const prepare = require('./dos-com.cjs')

const target = prepare(process.argv[2], process.argv[3], 'pci')
exercise(target, async ({ send, expect, exit }) => {
    // Leave a nonzero cache line in the IDE function before each reset.
    for (const action of ['cf9', 'host', 'quit']) {
        await expect(/^\[VGA\] Enter new date/)
        send('')
        await expect(/^\[VGA\] Enter new time/)
        send('')
        await expect(/^\[VGA\] C>$/)
        send(':g')
        const result = await expect(/^\[VGA\] PCI (CHECKED|FAILED)/)
        assert.equal(result[1], 'CHECKED')
        if (action === 'cf9') send('a')
        if (action === 'host') {
            send('b')
            await expect(/^Reset /)
            send('r')
        }
    }
    send('q')
    await expect(/^Stopped /)
    assert.equal(await exit, 0)
}).catch(error => {
    console.error(error)
    process.exitCode = 1
})
