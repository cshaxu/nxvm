// Observe actual VGA publication, then drive the same no-argument console as a user.
const assert = require('node:assert/strict')
const { spawn } = require('node:child_process')
const { createInterface } = require('node:readline')
const { setTimeout: delay } = require('node:timers/promises')

async function exercise(program, scenario) {
    const start = performance.now()
    const vm = spawn(program, [], { windowsHide: true, timeout: 45000 })
    const exit = new Promise((resolve, reject) => {
        vm.once('error', reject)
        vm.once('exit', resolve)
    })
    vm.stderr.pipe(process.stderr)
    const stream = createInterface({ input: vm.stdout })[Symbol.asyncIterator]()
    async function expect(pattern) {
        while (true) {
            const { value, done } = await stream.next()
            assert.ok(!done, 'Missing ' + pattern)
            console.log(value)
            const match = pattern.exec(value)
            if (match) return match
        }
    }
    function send(key) {
        vm.stdin.write(key + '\n')
    }
    try {
        if (scenario) return await scenario({ start, send, expect, exit })
        let epoch = start
        for (let pass = 0; pass < 2; ++pass) {
            if (process.argv[3] === 'monitor') {
                await expect(/^Running$/)
                await delay(200)
                send('a')
                send('m')
                await delay(1100)
                send(pass ? 'q' : 'p')
                await expect(pass ? /^Stopped / : /^Paused /)
                await expect(/^IRQ0=[1-9]\d* IRQ8=[1-9]\d* CMOS=3F00/)
                await expect(/^A20=A55A IRQ1=2 IRQ12=3 keys=00001E9E mouse=00080500/)
                await expect(/^DMA=6655 TC=1/)
                await expect(/^Guest .*Active host .*Speed [0-9.]+x/)
                if (pass) {
                    assert.equal(await exit, 0)
                    return
                }
                send('r')
                await expect(/^Running$/)
                send('b')
                await expect(/^Reset /)
                send('r')
                continue
            }
            await expect(/^Start SeaVGABIOS/)
            await expect(/^set VGA mode 3/)
            await expect(/^\[VGA\] SeaBIOS \(version 1\.16\.3/)
            await expect(/^\[VGA\] No bootable device\./)
            console.log('POST ms', (performance.now() - epoch).toFixed(3))
            send('p')
            await expect(/^Paused /)
            await expect(/^BIOS keyboard head=001E tail=001E$/)
            send('r')
            await expect(/^Running$/)
            send('a')
            await delay(250)
            send('p')
            const first = await expect(/^Paused .*ticks=(\d+)/)
            await expect(/^BIOS keyboard head=001E tail=0020 key=1E61/)
            await expect(/^VGA ROM bytes delivered: 38912/)
            send('r')
            await expect(/^Running$/)
            send('a')
            await delay(500)
            send('p')
            const second = await expect(/^Paused .*ticks=(\d+)/)
            assert.ok(BigInt(second[1]) > BigInt(first[1]) + 100000000n, 'Clock stalled after key')
            await expect(/^BIOS keyboard head=001E tail=0022 key=1E61/)
            if (pass === 0) {
                send('r')
                await expect(/^Running$/)
                epoch = performance.now()
                send('b')
                await expect(/^Reset /)
                send('r')
            }
        }
        const end = performance.now()
        send('q')
        await expect(/^Stopped /)
        assert.equal(await exit, 0)
        console.log('Quit to exit ms', (performance.now() - end).toFixed(3))
    } finally {
        if (vm.exitCode === null) vm.kill()
    }
}

module.exports = exercise

if (require.main === module) {
    // The diskless monitor still discovers the host's optical controllers.
    const fs = require('node:fs')
    const path = require('node:path')
    const monitor = process.argv[3] === 'monitor'
    const dir = require('../../../../tools/shared/workspace.js').fixture(monitor ? 'monitor' : 'post')
    const program = path.join(dir, 'runos.exe')
    fs.copyFileSync(process.argv[2], program)
    if (!monitor) {
        for (const name of ['bios.bin', 'vgabios-isavga.bin'])
            fs.copyFileSync(path.join(path.dirname(process.argv[2]), name), path.join(dir, name))
    }
    fs.writeFileSync(path.join(dir, 'runos.ini'), '[machine]\nscsi_controller=pcscsi\n[media]\nfixed_disk0=\n')
    exercise(program).catch(error => {
        console.error(error)
        process.exitCode = 1
    })
}
