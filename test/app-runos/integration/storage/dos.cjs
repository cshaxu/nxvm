const assert = require('node:assert/strict')
const fs = require('node:fs')
const path = require('node:path')
const { createHash, randomInt } = require('node:crypto')
const exercise = require('../product/post.cjs')
const { footer, fixture } = require('../../storage/fixed.cjs')

// Only a disposable clone of the qualified owner-supplied DOS image is booted.
const source = path.resolve(process.argv[2])
const raw = fs.readFileSync(process.argv[3])
assert.equal(createHash('sha256').update(raw).digest('hex'),
    '61e5cdc0b76151cc65b73eb44094738b9de86052b1b07f20fc03205984cd77e1')
const dir = fs.mkdtempSync(path.resolve('dos-'))
const exe = path.join(dir, 'runos.exe')
const disk = fixture('dos.vhd')
for (const file of ['bios.bin', 'vgabios-isavga.bin'])
    fs.copyFileSync(path.join(path.dirname(source), file), path.join(dir, file))
fs.copyFileSync(source, exe)
const ini = path.join(dir, 'runos.ini')
const end = footer(raw.length)
// Windows cannot assign a disk signature on read-only attach. Initialize
// the reserved field on the in-memory clone before the first guest boot.
// The complete prepared MBR remains the reference for all three launches.
assert.equal(raw.readUInt32LE(440), 0)
raw.writeUInt32LE(randomInt(1, 0x100000000), 440)
fs.writeFileSync(disk, Buffer.concat([raw, end]))
console.log(disk)

async function run(mode, write) {
    fs.writeFileSync(ini, '[media]\nfixed_disk0=' + disk + '\nfixed_disk0_mode=' + mode + '\n')
    await exercise(exe, async ({ start, send, expect, exit }) => {
        await expect(mode === 'overlay' ? /^Overlay .* VHD:/ : /^Direct - Exclusive VHD:/)
        const times = []
        let epoch = start
        for (let pass = 0; pass <= Number(write); pass++) {
            await expect(/^\[VGA\] Booting from Hard Disk/)
            await expect(/^\[VGA\] Enter new date/)
            send('')
            await expect(/^\[VGA\] Enter new time/)
            send('')
            await expect(/^\[VGA\] Microsoft.*Version 5.00/)
            await expect(/^\[VGA\] C>$/)
            times.push(performance.now() - epoch)
            if (!write || pass) break
            epoch = performance.now()
            send(':echo runos64>runos.txt')
            await expect(/^\[VGA\] C>echo runos64>runos.txt$/)
            await expect(/^\[VGA\] C>$/)
            times.push(performance.now() - epoch)
            epoch = performance.now()
            send('b')
            await expect(/^Reset /)
            assert.throws(() => fs.closeSync(fs.openSync(disk, 'r+')), /EBUSY|EPERM|EACCES/)
            send('r')
        }
        send(':type runos.txt')
        await expect(/^\[VGA\] runos64$/)
        await expect(/^\[VGA\] C>$/)
        epoch = performance.now()
        send('q')
        await expect(/^Stopped /)
        await expect(/^Guest /)
        await expect(/^Host CPU /)
        assert.equal(await exit, 0)
        const quit = performance.now() - epoch
        console.log('Timing ms', JSON.stringify({ mode, write, times, quit }))
        assert.ok(quit < 1000 && times.every(t => t < 10000))
    })
    const bytes = fs.readFileSync(disk)
    assert.equal(bytes.length, raw.length + end.length)
    assert.ok(bytes.subarray(0, 512).equals(raw.subarray(0, 512)))
    assert.ok(bytes.subarray(-512).equals(end))
    if (mode === 'overlay') assert.ok(bytes.subarray(0, raw.length).equals(raw))
    else assert.ok(bytes.includes('runos64\r\n'))
}

async function verify() {
    // DOS must read its own overlay write after reset, even on a read-only base.
    fs.chmodSync(disk, 0o444)
    try {
        await run('overlay', true)
    } finally {
        fs.chmodSync(disk, 0o666)
    }
    await run('direct', true)
    await run('direct', false)
}

verify().catch(error => {
    console.error(error)
    process.exitCode = 1
})
