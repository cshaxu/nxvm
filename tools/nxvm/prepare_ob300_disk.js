'use strict';

// The ATA image needs exact binary FAT16 fields and original ZIP metadata.
const fs = require('node:fs');
const { readZip } = require('../shared/read_zip');
const { crc32 } = require('node:zlib');

const sector = 512;
const cylinders = 32;
const heads = 16;
const tracks = 63;
const sectors = cylinders * heads * tracks;
const partition = tracks;
const fatSectors = 127;
const rootEntries = 512;
const entryBytes = 32;
const dataSector = partition + 1 + 2 * fatSectors + rootEntries * entryBytes / sector;
const dosName = /^[A-Z0-9_~!#$%&'()@^{}-]{1,8}(\.[A-Z0-9_~!#$%&'()@^{}-]{1,3})?(?![\s\S])/;

function directoryEntry(name, attributes, cluster, size, time = 0, date = 33) {
    const [base, extension = ''] = name === '.' || name === '..' ? [name] : name.split('.');
    const entry = Buffer.alloc(entryBytes);
    entry.write(base.padEnd(8) + extension.padEnd(3), 'ascii');
    entry[11] = attributes;
    entry.writeUInt16LE(time, 22);
    entry.writeUInt16LE(date, 24);
    entry.writeUInt16LE(cluster, 26);
    entry.writeUInt32LE(size, 28);
    return entry;
}

function restore(archive) {
    const records = new Map();
    const directories = new Map([['', null]]);
    const files = new Map();
    for (const entry of readZip(archive)) {
        const directory = entry.name.endsWith('/');
        const key = entry.name.replace(/\/$/, '').toUpperCase();
        const components = key.split('/');
        if (/[^\x00-\x7f]/.test(entry.name) || !components.every(name => dosName.test(name))) {
            throw new Error(`Expected a DOS 8.3 path: ${entry.name}`);
        }
        if ((entry.attributes >>> 16 & 0xf000) === 0xa000 || records.has(key)) {
            throw new Error(`Unsupported or duplicate entry: ${entry.name}`);
        }
        records.set(key, entry);
        for (let level = 1; level < components.length; level++) {
            const parent = components.slice(0, level).join('/');
            if (!directories.has(parent)) directories.set(parent, null);
        }
        if (directory) directories.set(key, entry);
        else files.set(key, entry);
    }
    for (const key of files.keys()) {
        if (directories.has(key)) throw new Error('An archive path is both a file and a directory');
    }
    if (!files.has('CONFIG.SYS') || !files.has('AUTOEXEC.BAT')) {
        throw new Error('Expected CONFIG.SYS and AUTOEXEC.BAT in the backup root');
    }

    function parent(key) { return key.slice(0, Math.max(0, key.lastIndexOf('/'))); }
    const children = new Map([...directories.keys()].map(key => [key, []]));
    const ordered = [...directories.keys(), ...files.keys()].filter(Boolean);
    function comparePaths(left, right) {
        const a = left.split('/');
        const b = right.split('/');
        for (let i = 0; i < Math.min(a.length, b.length); i++) {
            if (a[i] !== b[i]) return a[i] < b[i] ? -1 : 1;
        }
        return a.length - b.length;
    }
    for (const key of ordered.sort(comparePaths)) children.get(parent(key)).push(key);
    if (children.get('').length > rootEntries) throw new Error('Backup exceeds the FAT16 root directory');

    const image = Buffer.alloc(sectors * sector);
    Buffer.from([0x80, 1, 1, 0, 0x06, heads - 1, tracks, cylinders - 1]).copy(image, 446);
    image.writeUInt32LE(partition, 454);
    image.writeUInt32LE(sectors - partition, 458);
    image.writeUInt16LE(0xaa55, 510);
    const boot = image.subarray(partition * sector, (partition + 1) * sector);
    Buffer.from([0xeb, 0x3c, 0x90]).copy(boot);
    boot.write('MSDOS5.0', 3, 'ascii');
    boot.writeUInt16LE(sector, 11);
    boot[13] = 1;
    boot.writeUInt16LE(1, 14);
    boot[16] = 2;
    boot.writeUInt16LE(rootEntries, 17);
    boot.writeUInt16LE(sectors - partition, 19);
    boot[21] = 0xf8;
    boot.writeUInt16LE(fatSectors, 22);
    boot.writeUInt16LE(tracks, 24);
    boot.writeUInt16LE(heads, 26);
    boot.writeUInt32LE(partition, 28);
    Buffer.from([0x80, 0x00, 0x29]).copy(boot, 36);
    boot.write('OB30MYOB300    FAT16   ', 39, 'ascii');
    boot.writeUInt16LE(0xaa55, 510);

    const fat = [0xfff8, 0xffff];
    const clusters = new Map([['', 0]]);
    const sizes = new Map();
    for (const [key, entries] of children) {
        if (key) sizes.set(key, (entries.length + 2) * entryBytes);
    }
    for (const [key, entry] of files) sizes.set(key, entry.size);
    for (const [key, bytes] of sizes) {
        const count = Math.ceil(bytes / sector);
        if (fat.length + count - 2 > sectors - dataSector) throw new Error('Backup exceeds the FAT16 data area');
        clusters.set(key, count ? fat.length : 0);
        for (let i = 1; i < count; i++) fat.push(fat.length + 1);
        if (count) fat.push(0xffff);
    }
    for (let copy = 0; copy < 2; copy++) {
        const start = (partition + 1 + copy * fatSectors) * sector;
        for (const [index, next] of fat.entries()) image.writeUInt16LE(next, start + 2 * index);
    }
    function startOf(key) { return (dataSector + clusters.get(key) - 2) * sector; }
    for (const [key, entries] of children) {
        let start = (partition + 1 + 2 * fatSectors) * sector;
        if (key) {
            const own = directories.get(key);
            start = startOf(key);
            directoryEntry('.', 0x10, clusters.get(key), 0, own?.time, own?.date).copy(image, start);
            directoryEntry('..', 0x10, clusters.get(parent(key)), 0, own?.time, own?.date).copy(image, start + entryBytes);
            start += 2 * entryBytes;
        }
        for (const child of entries) {
            const entry = records.get(child);
            const attribute = (entry?.attributes & 0x27) | (directories.has(child) ? 0x10 : 0x20);
            const name = child.slice(child.lastIndexOf('/') + 1);
            directoryEntry(name, attribute, clusters.get(child), files.get(child)?.size || 0, entry?.time, entry?.date)
                .copy(image, start);
            start += entryBytes;
        }
    }
    for (const [key, entry] of files) {
        if (!entry.size) continue;
        const contents = entry.read();
        if (crc32(contents) !== entry.crc) throw new Error(`ZIP CRC mismatch: ${entry.name}`);
        contents.copy(image, startOf(key));
    }
    return image;
}

try {
    const [archive, image, ...extra] = process.argv.slice(2);
    if (!archive || !image || extra.length) throw new Error('Usage: node prepare_ob300_disk.js <backup.zip> <new-image>');
    const contents = restore(fs.readFileSync(archive));
    fs.writeFileSync(image, contents, { flag: 'wx' });
} catch (error) {
    console.error(error.message);
    process.exitCode = 1;
}
