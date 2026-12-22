'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { crc32, deflateRawSync } = require('node:zlib');
const { verifyInventory, digest } = require('../../../../tools/myraidenii/verify_rom_inventory');

// Assemble headers directly to exercise duplicate names and inconsistent
// declared lengths that archive-writing libraries normally prevent.
function zip(members) {
    const locals = [];
    const central = [];
    let offset = 0;
    for (const member of members) {
        const name = Buffer.from(member.name, 'ascii');
        const contents = Buffer.from(member.bytes);
        const compressed = deflateRawSync(contents);
        const local = Buffer.alloc(30);
        local.writeUInt32LE(0x04034b50);
        local.writeUInt16LE(20, 4);
        local.writeUInt16LE(8, 8);
        local.writeUInt32LE(crc32(contents), 14);
        local.writeUInt32LE(compressed.length, 18);
        local.writeUInt32LE(contents.length, 22);
        local.writeUInt16LE(name.length, 26);
        locals.push(local, name, compressed);

        const directory = Buffer.alloc(46);
        directory.writeUInt32LE(0x02014b50);
        local.copy(directory, 6, 4, 28);
        directory.writeUInt32LE(member.declaredSize ?? contents.length, 24);
        directory.writeUInt32LE(offset, 42);
        central.push(directory, name);
        offset += local.length + name.length + compressed.length;
    }
    const directory = Buffer.concat(central);
    const end = Buffer.alloc(22);
    end.writeUInt32LE(0x06054b50);
    end.writeUInt16LE(members.length, 8);
    end.writeUInt16LE(members.length, 10);
    end.writeUInt32LE(directory.length, 12);
    end.writeUInt32LE(offset, 16);
    return Buffer.concat([...locals, directory, end]);
}

const base = [
    { name: 'even.bin', bytes: [1, 2, 3, 4] },
    { name: 'odd.bin', bytes: [5, 6, 7, 8] },
    { name: 'logic.jed', bytes: [9, 10] }
];
const identity = base.map(({ name, bytes }) => ({
    name, bytes: bytes.length, sha1: digest(Buffer.from(bytes), 'sha1'), sha256: digest(Buffer.from(bytes), 'sha256')
}));
const templateRoot = process.argv[2];
const args = process.argv.slice(3);
if (!templateRoot || args.length) throw new Error('Expected one build-directory scratch prefix');
const scratch = require('../../../../tools/shared/workspace.js').fixture('raid-rom-inventory');
const archivePath = path.join(scratch, 'input.zip');
const inventoryPath = path.join(scratch, 'inventory.json');
let checked = 0;

function check(label, members, expectedError, edit = () => {}) {
    const archive = zip(members);
    const manifest = {
        schema: 'myraidenii-rom-inventory-v1',
        archive: { bytes: archive.length, sha256: digest(archive, 'sha256'), entry_count: base.length },
        runtime_images: structuredClone(identity.slice(0, 2)),
        extra_nonruntime_images: structuredClone(identity.slice(2))
    };
    edit(manifest);
    fs.writeFileSync(archivePath, archive);
    fs.writeFileSync(inventoryPath, JSON.stringify(manifest));
    if (expectedError) assert.throws(() => verifyInventory(inventoryPath, archivePath), new RegExp(expectedError), label);
    else {
        const { summary } = verifyInventory(inventoryPath, archivePath);
        assert.deepEqual(summary, { marker: 'MYRAIDENII:ROM-INVENTORY:OK',
            archive_sha256: manifest.archive.sha256, runtime_images: 2, extra_nonruntime_images: 1 });
    }
    checked++;
}

function replaceOdd(fields) { return [base[0], { ...base[1], ...fields }, base[2]]; }
try {
    check('valid', base);
    check('schema', base, 'Unsupported inventory schema', m => { m.schema = 'old-format'; });
    check('missing', replaceOdd({ name: 'other.bin' }), 'Missing image: odd.bin');
    check('length', replaceOdd({ bytes: [5, 6, 7] }), 'Image length mismatch: odd.bin');
    check('content', replaceOdd({ bytes: [5, 6, 7, 0] }), 'SHA1 mismatch: odd.bin');
    check('sha256', base, 'SHA256 mismatch: even.bin', m => { m.runtime_images[0].sha256 = '0'.repeat(64); });
    check('duplicate', [base[0], base[0], base[2]], 'Duplicate archive member: even.bin');
    check('case-collision', replaceOdd({ name: 'EVEN.BIN' }), 'Duplicate archive member: EVEN.BIN');
    check('path', replaceOdd({ name: '../odd.bin' }), 'Invalid archive member name');
    check('name-case', replaceOdd({ name: 'ODD.BIN' }), 'Image name case mismatch: odd.bin');
    check('hash-format', base, 'Invalid SHA1: even.bin', m => { m.runtime_images[0].sha1 = 'invalid'; });
    check('size-bound', base, 'Image exceeds supported ROM size: even.bin', m => { m.runtime_images[0].bytes = 2097153; });
    check('inventory-duplicate', base, 'Duplicate inventory image: even.bin', m => { m.runtime_images[1].name = 'even.bin'; });
    check('container', base, 'Archive SHA256 mismatch', m => { m.archive.sha256 = '0'.repeat(64); });
    check('entry-count', base, 'Inventory entry count mismatch', m => { m.archive.entry_count = 4; });
    check('member-bound', base, 'Archive contains too many images', m => { m.archive.entry_count = 16; });
    check('container-bound', base, 'Archive exceeds supported size', m => { m.archive.bytes = 33554433; });
    check('expansion-bound', replaceOdd({ bytes: Buffer.alloc(20000), declaredSize: 4 }), 'Image expands beyond declared length: odd.bin');
    console.log(`MYRAIDENII:ROM-INVENTORY-UNIT:OK (${checked} cases)`);
} finally {
    fs.rmSync(archivePath, { force: true });
    fs.rmSync(inventoryPath, { force: true });
    fs.rmdirSync(scratch);
}
