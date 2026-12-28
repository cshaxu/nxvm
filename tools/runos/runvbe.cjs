// Pack the guest add-on into a non-bootable 1.44 MB FAT12 disk.
const fs = require('node:fs')
const dir = process.argv[2]
const image = Buffer.alloc(2880 * 512)
image.write('RUNOS   ', 3)
image.writeUInt16LE(512, 11)
image[13] = 1
image[14] = 1
image[16] = 2
image[17] = 224
image.writeUInt16LE(2880, 19)
image[21] = 0xf0
image[22] = 9
image[24] = 18
image[26] = 2
image[38] = 0x29
image.writeUInt32LE(0x32534f52, 39)
image.write('RUNVBE     FAT12   ', 43)
image.set([0xeb, 0x3c, 0x90])
image.set([0xcd, 0x18], 62)
image.writeUInt16LE(0xaa55, 510)
const fat = image.subarray(512, 5120)
fat.set([0xf0, 0xff, 0xff])
let cluster = 2
let entry = 19 * 512
const mode = process.argv[3] ?? '--vbe'
const files = {
    '--glass': [['glass', 'exe'], ['transfer', 'exe']],
    '--wddm': [['runwdm', 'inf'], ['runwdm', 'sys'], ['runumd', 'dll'], ['runguest', 'exe']],
    '--vbe': [['runvbe', 'inf'], ['runvbe', 'sys'], ['runguest', 'exe'], ['runcom', 'inf'], ['runcom', 'dll'], ['runcom', 'exe']]
}
const entries = files[mode === '--check' ? '--vbe' : mode]
if (mode === '--check') entries.push(['check', 'exe'])
for (const [name, ext] of entries) {
    const bytes = fs.readFileSync(dir + '/' + name + '.' + ext)
    image.write(name.toUpperCase().padEnd(8) + ext.toUpperCase(), entry)
    image[entry + 11] = 0x21
    image.writeUInt16LE(0x5c94, entry + 24)
    image.writeUInt16LE(cluster, entry + 26)
    image.writeUInt32LE(bytes.length, entry + 28)
    image.set(bytes, (31 + cluster) * 512)
    entry += 32
    for (let left = bytes.length; left > 0; left -= 512) {
        const index = (cluster * 3) >> 1
        const next = left > 512 ? cluster + 1 : 0xfff
        fat.writeUInt16LE(fat.readUInt16LE(index) | (next << ((cluster & 1) * 4)), index)
        ++cluster
    }
}
image.set(fat, 5120)
fs.writeFileSync(dir + (mode === '--glass' ? '/glass.img' : '/runvbe.img'), image)
