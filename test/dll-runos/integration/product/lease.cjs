const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const { spawn, spawnSync } = require('node:child_process')
const { once } = require('node:events')
const { createInterface } = require('node:readline')
const { footer, checksum, fixture } = require('../../storage/fixed.cjs')

const source = path.resolve(process.argv[2])
const dir = require('../../../../tools/shared/workspace.js').fixture('lease')
const { stage, vm: header } = require('./stage.cjs')
const exe = stage(dir, source, process.argv[4])
const resources = path.join(dir, 'runos')
const ini = path.join(dir, 'nxvm.ini')
const disk = fixture('test disk#1;2.vhd')
const payload = Buffer.alloc(100800 * 512)
const options = { windowsHide: true, timeout: 10000 }
function reject(pattern, code = 1) {
    const result = spawnSync(exe, [], { ...options, encoding: 'utf8', input: 'q\n' })
    assert.equal(result.status, code, result.stderr)
    assert.match(result.stderr, pattern)
}

async function exercise() {
    reject(/nxvm\.ini/, 2)
    fs.writeFileSync(ini, header + '[runos]\nscsi_controller=pcscsi\nfixed_disk0=\nfixed_disk0=duplicate\n')
    reject(/nxvm\.ini/, 2)
    fs.writeFileSync(ini, header + 'initial_full_screen=2\n[runos]\nscsi_controller=pcscsi\nfixed_disk0=\n')
    reject(/nxvm\.ini/, 2)
    for (const vram of ['15360', '263168', '16384.5', '16385', '-16384', '262144x', '131072\nvram_kib=98304']) {
        fs.writeFileSync(ini, header + '[runos]\nscsi_controller=pcscsi\nvram_kib=' + vram + '\nfixed_disk0=\n')
        reject(/nxvm\.ini/, 2)
    }
    for (const memory of ['4195328', '2097153', '2097152x', '2097152\nmemory_kib=1048576']) {
        fs.writeFileSync(ini, header + '[runos]\nscsi_controller=pcscsi\nmemory_kib=' + memory + '\nfixed_disk0=\n')
        reject(/nxvm\.ini/, 2)
    }
    fs.writeFileSync(ini, header + '[runos]\nscsi_controller=pcscsi\nmemory_kib=4194304\nfixed_disk0=\n')
    const rom = path.join(resources, 'vgabios-isavga.bin')
    const original = fs.readFileSync(rom)
    const corrupt = Buffer.from(original)
    corrupt[0] ^= 1
    for (const bad of [original.subarray(1), Buffer.concat([original, Buffer.alloc(1)]), corrupt]) {
        fs.writeFileSync(rom, bad)
        reject(/verified SeaBIOS/)
    }
    fs.writeFileSync(rom, original)
    for (const value of ['"unfinished', 'C:relative', '/root', '\\root', '\n[runos]', '\n#comment', '\0']) {
        fs.writeFileSync(ini, header + '[runos]\nscsi_controller=pcscsi\nfixed_disk0=' + value + '\n')
        reject(/nxvm\.ini/, 2)
    }
    fs.writeFileSync(ini, '\ufeff' + header + '[default]\nfixed_disk0=ignored.img\n[runos]\nscsi_controller=pcscsi\nfixed_disk0 = ' + path.relative(dir, disk) + '\r\n')
    const relativeIni = fs.readFileSync(ini)
    fs.appendFileSync(ini, 'fixed_disk0_mode=readonly\n')
    reject(/nxvm\.ini/, 2)
    fs.writeFileSync(ini, relativeIni)
    fs.appendFileSync(ini, 'fixed_disk0_mode=overaly\n')
    reject(/nxvm\.ini/, 2)
    for (const value of ['usb,cdrom,usb,hdd', 'cdrom,hdd', 'usb,cdrom,fdd,hd', 'usb,cdrom,fdd,hddx', 'usb,cdrom,fdd,hdd,']) {
        fs.writeFileSync(ini, header + '[runos]\nfixed_disk0=\nscsi_controller=lsi\nboot_sequence=' + value + '\n')
        reject(/nxvm\.ini/, 2)
    }
    for (const value of ['acpi=on', 'network=nat\nacpi=0', 'memory_mib=2048', 'vram_mib=16', 'display=console', 'console_control=1']) {
        fs.writeFileSync(ini, header + '[runos]\nscsi_controller=lsi\nfixed_disk0=\n' + value + '\n')
        reject(/invalid \[runos\] settings in nxvm\.ini/, 2)
    }
    for (const value of ['', 'scsi_controller=unknown', 'scsi_controller=lsi\nscsi_controller=pcscsi']) {
        fs.writeFileSync(ini, header + '[runos]\nfixed_disk0=\n' + value + '\n')
        reject(/nxvm\.ini/, 2)
    }
    fs.writeFileSync(ini, relativeIni.toString()
        .replace('[runos]', '; startup\n[ runos ]\nboot_sequence="hdd, fdd, cdrom, usb"')
        .replace(/fixed_disk0 = (.*)/, 'fixed_disk0 = "$1"'))
    const end = footer(payload.length)
    for (const change of [
        f => f[64] ^= 1,
        f => { f[63] = 3; checksum(f) },
        f => { f[48] = 1; checksum(f) },
        f => { f[16] = 0; checksum(f) }
    ]) {
        const bad = Buffer.from(end)
        change(bad)
        fs.writeFileSync(disk, Buffer.concat([payload, bad]))
        reject(/valid fixed VHD/)
    }
    assemble('ata').copy(payload)
    const image = Buffer.concat([payload, end])
    fs.writeFileSync(disk, image)
    const kit = path.join(resources, 'runvbe.img')
    fs.writeFileSync(kit, Buffer.alloc(1))
    try { reject(/runvbe\.img/) } finally { fs.unlinkSync(kit) }
    await launch(100800, ['EDD', 'CHS', 'CMOS', 'ID', 'ABRT', 'IRQ', 'NEXT', 'RESET'])
    assert.ok(fs.readFileSync(disk).equals(image))
    assemble('trace').copy(payload)
    fs.writeFileSync(disk, Buffer.concat([payload, end]))
    await launch(100800, [], true)
    await translated()
    await extended()
    await powerCycle('power', ['PM RESET', 'PM SCI', 'ACPI S5 power off'])
    await powerCycle('apm', ['APM power off'])
    for (const file of [ini, exe, path.join(dir, 'runoswhp.dll'), path.join(resources, 'bios.bin'), path.join(resources, 'vgabios-isavga.bin')])
        fs.unlinkSync(file)
    fs.rmdirSync(resources)
    fs.rmdirSync(dir)
}

async function powerCycle(probe, expected) {
    const bytes = 2 * 16 * 63 * 512
    const image = Buffer.concat([assemble(probe), Buffer.alloc(bytes - 512), footer(bytes)])
    fs.writeFileSync(disk, image)
    fs.writeFileSync(ini, header + '[runos]\nscsi_controller=pcscsi\nboot_sequence=hdd,usb,cdrom,fdd\nfixed_disk0=' + disk + '\nfixed_disk0_mode=overlay\n')
    const vm = spawn(exe, [], { windowsHide: true, timeout: 20000 })
    const closed = once(vm, 'close')
    vm.stderr.pipe(process.stderr)
    const events = []
    for await (const line of createInterface({ input: vm.stdout })) {
        if (line.startsWith('PM ') || line.startsWith('ACPI ') || line.startsWith('APM ')) events.push(line)
        if (line === expected.at(-1)) vm.stdin.end()
    }
    assert.deepEqual(events, expected)
    assert.equal((await closed)[0], 0)
    assert.deepEqual(fs.readFileSync(disk), image)
}

function assemble(name) {
    const mbr = path.join(dir, 'ata.bin')
    const probe = path.resolve(__dirname, '../firmware/' + name + '.asm')
    const assembly = spawnSync(process.argv[3], ['-f', 'bin', probe, '-o', mbr], options)
    assert.equal(assembly.status, 0)
    const code = fs.readFileSync(mbr)
    assert.equal(code.length, 512)
    fs.unlinkSync(mbr)
    return code
}

async function launch(sectors, checkpoints, interleave = false) {
    const vm = spawn(exe, [], options)
    const closed = once(vm, 'close')
    vm.stderr.pipe(process.stderr)
    try {
        const observed = []
        let released = false
        for await (const line of createInterface({ input: vm.stdout })) {
            if (line.includes('Exclusive VHD: ' + sectors + ' sectors')) observed.push('LEASE')
            if (interleave && !released && line.startsWith('[VGA] TRACE-WAIT')) {
                released = true
                vm.stdin.write('a\n')
            }
            // SeaBIOS reports ATA controller inventory before entering the MBR.
            if (line.startsWith('ATA ') && !line.startsWith('ATA controller ')) observed.push(line.slice(4))
            if (checkpoints.length && line === 'Running') {
                reject(/valid fixed VHD/)
            }
            if (line === 'ATA PASS' || line === 'ATA FAIL') {
                vm.stdin.end('q\n')
                break
            }
        }
        assert.equal(released, interleave)
        assert.deepEqual(observed, ['LEASE', ...checkpoints, 'PASS'])
        assert.equal((await closed)[0], 0)
    } finally {
        if (vm.exitCode === null) vm.kill()
        await closed
    }
}

async function translated() {
    const sectors = 4092 * 16 * 63
    const end = footer(sectors * 512)
    const fd = fs.openSync(disk, 'w')
    fs.writeSync(fd, assemble('translated'))
    fs.writeSync(fd, end, 0, 512, sectors * 512)
    fs.closeSync(fd)
    await launch(sectors, [])
    const check = fs.openSync(disk, 'r')
    const block = Buffer.alloc(512)
    assert.equal(fs.readSync(check, block, 0, 512, 1032192 * 512), 512)
    assert.deepEqual(block, Buffer.alloc(512, Buffer.from([0x5a, 0xa5])))
    assert.equal(fs.readSync(check, block, 0, 512, sectors * 512), 512)
    assert.deepEqual(block, end)
    fs.closeSync(check)
}

async function extended() {
    const sectors = 0x10000002
    const end = footer(payload.length)
    for (const offset of [40, 48]) end.writeBigUInt64BE(BigInt(sectors) * 512n, offset)
    end.writeUInt16BE(65535, 56)
    end[59] = 255
    checksum(end)
    const boot = assemble('extended')
    fs.writeFileSync(disk, boot)
    const sparse = spawnSync('fsutil.exe', ['sparse', 'setflag', disk], options)
    assert.equal(sparse.status, 0, String(sparse.stdout))
    const fd = fs.openSync(disk, 'r+')
    try {
        fs.writeSync(fd, Buffer.alloc(512, 0xa5), 0, 512, 0xfffffff * 512)
        fs.writeSync(fd, Buffer.alloc(512, 0x5a), 0, 512, 0x10000000 * 512)
        fs.writeSync(fd, end, 0, 512, sectors * 512)
    } finally {
        fs.closeSync(fd)
    }
    await launch(sectors, ['EXT'])
    const check = fs.openSync(disk, 'r')
    try {
        assert.equal(fs.fstatSync(check).size, (sectors + 1) * 512)
        const block = Buffer.alloc(512)
        for (const [lba, expected] of [[0, boot], [1, Buffer.alloc(512)],
            [sectors - 1, Buffer.alloc(512, 0xcc)], [sectors, end]]) {
            assert.equal(fs.readSync(check, block, 0, 512, lba * 512), 512)
            assert.deepEqual(block, expected)
        }
    } finally {
        fs.closeSync(check)
    }
}

exercise().catch(error => {
    console.error(error)
    process.exitCode = 1
})
