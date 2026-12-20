const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const { execFileSync } = require('node:child_process')
const { createHash } = require('node:crypto')
const { footer, fixture } = require('../../storage/fixed.cjs')

module.exports = function prepare(exe, source, workload) {
    // Only the pinned DOS 5 fixture, with a single FAT16 partition.
    const raw = fs.readFileSync(source)
    assert.equal(createHash('sha256').update(raw).digest('hex'),
        '61e5cdc0b76151cc65b73eb44094738b9de86052b1b07f20fc03205984cd77e1')
    const dir = fs.mkdtempSync(path.resolve(workload + '-'))
    const com = path.join(dir, 'g.com')
    execFileSync('nasm', ['-f', 'bin', path.join(__dirname, workload + '.asm'), '-o', com])
    const code = fs.readFileSync(com)
    const fat = (63 + 1) * 512
    const mirror = fat + 99 * 512
    const root = mirror + 99 * 512
    const data = root + 32 * 512
    const cluster = 4 * 512
    assert(code.length <= cluster)
    let entry = root
    while (entry < data && raw[entry] !== 0) entry += 32
    assert(entry < data)
    let id = 2
    while (raw.readUInt16LE(fat + id * 2)) ++id
    assert(data + (id - 1) * cluster <= raw.length)
    for (const copy of [fat, mirror]) {
        assert.equal(raw.readUInt16LE(copy + id * 2), 0)
        raw.writeUInt16LE(0xffff, copy + id * 2)
    }
    raw.fill(0, entry, entry + 32)
    raw.write('G       COM', entry)
    raw[entry + 11] = 32
    raw.writeUInt16LE(id, entry + 26)
    raw.writeUInt32LE(code.length, entry + 28)
    code.copy(raw, data + (id - 2) * cluster)
    for (const name of ['bios.bin', 'vgabios-isavga.bin'])
        fs.copyFileSync(path.join(path.dirname(exe), name), path.join(dir, name))
    const target = path.join(dir, 'runos.exe')
    fs.copyFileSync(exe, target)
    const disk = fixture('dos.vhd')
    fs.writeFileSync(disk, Buffer.concat([raw, footer(raw.length)]))
    fs.writeFileSync(path.join(dir, 'runos.ini'), '[media]\nfixed_disk0=' + disk + '\n')
    console.log(dir)
    return { target, disk }
}
