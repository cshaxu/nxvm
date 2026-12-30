const assert = require('node:assert/strict')
const fs = require('node:fs')
const path = require('node:path')
const exercise = require('./post.cjs')
const { vm } = require('./stage.cjs')
const prepare = require('./dos-com.cjs')

const { target, disk } = prepare(process.argv[2], process.argv[4], 'pci')
async function scenario({ send, expect, exit }) {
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
}

async function verify() {
    const dir = path.dirname(target)
    const ini = path.join(dir, 'nxvm.ini')
    const original = fs.readFileSync(disk)
    const pattern = Buffer.alloc(512)
    for (let i = 0; i < 256; ++i) pattern.writeUInt16LE(256 - i, i * 2)
    assert.notDeepEqual(original.subarray(512, 1024), pattern)
    for (const mode of ['overlay', 'direct']) {
        fs.writeFileSync(ini, vm + '[machine]\nmemory_kib=4194304\nvram_kib=132096\nscsi_controller=pcscsi\nboot_sequence=hdd,usb,cdrom,fdd\nfixed_disk0=' + disk + '\nfixed_disk0_mode=' + mode + '\n')
        await exercise(target, scenario)
        const cold = fs.readFileSync(disk)
        if (mode === 'overlay') {
            assert.equal(cold.compare(original), 0)
        } else {
            assert.deepEqual(cold.subarray(512, 1024), pattern)
            assert.deepEqual(cold.subarray(0, 512), original.subarray(0, 512))
            assert.deepEqual(cold.subarray(-512), original.subarray(-512))
        }
    }
}

verify().catch(error => {
    console.error(error)
    process.exitCode = 1
})
