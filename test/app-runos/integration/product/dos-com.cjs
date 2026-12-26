const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const { execFileSync } = require('node:child_process')
const { footer, fixture, dosPayload } = require('../../storage/fixed.cjs')

module.exports = function prepare(exe, workload) {
    // Only the pinned DOS 5 fixture, with a single FAT16 partition.
    const raw = dosPayload()
    const dir = require('../../../../tools/shared/workspace.js').fixture(workload)
    const com = path.join(dir, 'g.com')
    execFileSync('nasm', ['-f', 'bin', path.join(__dirname, workload + '.asm'), '-o', com])
    const code = fs.readFileSync(com)
    const fat = (63 + 1) * 512
    const mirror = fat + 99 * 512
    const root = mirror + 99 * 512
    const data = root + 32 * 512
    const cluster = 4 * 512
    let entry = root
    while (entry < data && raw[entry] !== 0) entry += 32
    assert(entry < data)
    const chain = []
    for (let id = 2; chain.length * cluster < code.length; ++id) {
        assert(data + (id - 1) * cluster <= raw.length)
        if (raw.readUInt16LE(fat + id * 2)) continue
        assert.equal(raw.readUInt16LE(mirror + id * 2), 0)
        chain.push(id)
    }
    for (const [index, id] of chain.entries()) {
        const next = chain[index + 1] ?? 0xffff
        for (const copy of [fat, mirror]) raw.writeUInt16LE(next, copy + id * 2)
        const offset = index * cluster
        code.copy(raw, data + (id - 2) * cluster, offset, offset + cluster)
    }
    raw.fill(0, entry, entry + 32)
    raw.write('G       COM', entry)
    raw[entry + 11] = 32
    raw.writeUInt16LE(chain[0], entry + 26)
    raw.writeUInt32LE(code.length, entry + 28)
    for (const name of ['bios.bin', 'vgabios-isavga.bin'])
        fs.copyFileSync(path.join(path.dirname(exe), name), path.join(dir, name))
    const target = path.join(dir, 'runos.exe')
    fs.copyFileSync(exe, target)
    const disk = fixture('dos.vhd')
    fs.writeFileSync(disk, Buffer.concat([raw, footer(raw.length)]))
    const memory = workload === 'linear' ? 'memory_mib=1024\nvram_mib=16\n' : ''
    fs.writeFileSync(path.join(dir, 'runos.ini'), '[machine]\n' + memory + 'scsi_controller=pcscsi\nboot_sequence=hdd,usb,cdrom,fdd\n[media]\nfixed_disk0=' + disk + '\n')
    console.log(dir)
    return { target, disk }
}
