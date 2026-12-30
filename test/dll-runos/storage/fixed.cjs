const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const { spawnSync } = require('node:child_process')

function checksum(f) {
    f.writeUInt32BE(0, 64)
    f.writeUInt32BE(~f.reduce((a, b) => a + b, 0) >>> 0, 64)
}

// Fixtures use complete 16-head cylinders with 63 sectors per track.
function footer(bytes) {
    const f = Buffer.alloc(512)
    f.write('conectix')
    f.writeUInt32BE(2, 8)
    f.writeUInt32BE(0x10000, 12)
    f.fill(255, 16, 24)
    f.write('Rnos', 28)
    f.writeUInt32BE(0x10000, 32)
    f.write('Wi2k', 36)
    f.writeBigUInt64BE(BigInt(bytes), 40)
    f.writeBigUInt64BE(BigInt(bytes), 48)
    f.writeUInt16BE(bytes / (512 * 16 * 63), 56)
    f[58] = 16
    f[59] = 63
    f.writeUInt32BE(2, 60)
    f.write('a4184c645690447c8e85d39bcacb8872', 68, 'hex')
    checksum(f)
    return f
}

const media = path.resolve(__dirname, '../../../assets/runos/media')
const dos = path.join(media, 'dos.vhd')
const dosHash = '4d3560511f9a3b9bf53867d675364dcc620715f962e50f845f32a664d953767b'

function dosPayload() {
    const disk = fs.readFileSync(dos)
    assert.equal(require('node:crypto').createHash('sha256').update(disk).digest('hex'), dosHash)
    return disk.subarray(0, -512)
}

// Only destructive storage and injected COM workloads need private fixtures.
function fixture(name) {
    // VHDs must stay beside the five owner disks. Concurrent cases
    // claim the first free private media slot with exclusive mkdir.
    let dir
    for (let i = 0; i < 8; ++i) {
        const slot = path.join(media, '.test-slot-' + i)
        try { fs.mkdirSync(slot) }
        catch (e) { if (e.code === 'EEXIST') continue; throw e }
        dir = slot
        break
    }
    if (!dir) throw Error('All RunOS media slots occupied')
    const file = path.join(dir, name)
    process.once('exit', () => {
        fs.rmSync(file, { force: true })
        fs.rmdirSync(dir)
    })
    fs.closeSync(fs.openSync(file, 'wx'))
    return file
}

module.exports = { footer, checksum, fixture, media, dos, dosHash, dosPayload }

if (require.main === module) {
    const cwd = require('../../../tools/shared/workspace.js').fixture('extent')
    const file = fixture('fixed.vhd')
    const payload = Buffer.alloc(10080 * 512)
    const end = footer(payload.length)
    fs.writeFileSync(file, Buffer.concat([payload, end]))
    const result = spawnSync(process.argv[2], [file], { cwd, timeout: 5000, stdio: 'inherit' })
    assert.equal(result.status, 0)
    payload[510] = 0x55
    payload[511] = 0xaa
    payload[0] = payload[payload.length - 512] = 0x55
    payload[payload.length - 1] = 0xaa
    assert.deepEqual(fs.readFileSync(file), Buffer.concat([payload, end]))
    fs.rmdirSync(cwd)
}
