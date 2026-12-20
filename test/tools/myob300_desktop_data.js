'use strict';

// Pure data contracts: no desktop, media, product process or external input.
const assert = require('node:assert/strict');
const {createHash} = require('node:crypto');
const {inflateSync, crc32} = require('node:zlib');
const {post102, png, stagedIni, options} = require('../app-myob300/integration/desktop_probe');
const blink = ['640/400/481bc974', '640/400/d92cec49'];
assert(post102(blink[0], blink[1]) && post102(blink[1], blink[0]));
assert(!post102(blink[0], '640/475/68a22286'));
const pixels = Buffer.alloc(16 * 12 * 4);
for (let index = 0; index < pixels.length; index++) pixels[index] = (index * 17 + 13) & 255;
const image = png(16, 12, pixels);
assert.equal(createHash('sha256').update(image).digest('hex'),
    '95cb1b6afb78155ee438f0310b33aadc5f159f50aadf43a38e78d087d9f59005');
assert.equal(image.subarray(0, 8).toString('hex'), '89504e470d0a1a0a');
const compressed = [];
for (let offset = 8; offset < image.length;) {
    const length = image.readUInt32BE(offset);
    const kind = image.toString('ascii', offset + 4, offset + 8);
    const data = image.subarray(offset + 8, offset + 8 + length);
    assert.equal(crc32(image.subarray(offset + 4, offset + 8 + length)), image.readUInt32BE(offset + 8 + length));
    if (kind === 'IHDR') {
        assert.equal(data.readUInt32BE(), 16); assert.equal(data.readUInt32BE(4), 12);
        assert.equal(data[8], 8); assert.equal(data[9], 6);
    }
    if (kind === 'IDAT') compressed.push(data);
    offset += length + 12;
}
const raw = inflateSync(Buffer.concat(compressed));
assert.equal(raw.length, 12 * 65);
for (let y = 0; y < 12; y++) {
    assert.equal(raw[y * 65], 0);
    for (let x = 0; x < 16; x++) {
        const input = (y * 16 + x) * 4, output = y * 65 + 1 + x * 4;
        assert.deepEqual([...raw.subarray(output, output + 4)], [pixels[input + 2], pixels[input + 1], pixels[input], 255]);
    }
}
const config = '[presentation]\ndisplay=console\nconsole_control=0\n[media]\nfixed_disk0=old\n';
assert.equal(stagedIni(config), '[presentation]\ndisplay = window\nconsole_control = 1\n\n[media]\nfixed_disk0 = ../../../nxvm-assets/media-nxvm/ob300/ob300-c.img|overlay\n\n');
assert.throws(() => stagedIni(config + '[presentation]\na=b\n'));
assert.throws(() => stagedIni(config.replace('display=console', 'display=console\ndisplay=window')));
assert.throws(() => stagedIni('[media]\na=b\n'));
const args = ['--exe','e','--ini','i','--card','c','--disk','d','--cmos','m','--work','w','--native-probe','n'];
assert.equal(options(args).seconds, 180);
assert.throws(() => options([...args, '--seconds', '0']));
assert.throws(() => options([...args, '--seconds', '301']));
assert.throws(() => options([...args, '--launch-selected']));
console.log('MyOB300 staged INI, PNG bytes/readback and option bounds: pass');
