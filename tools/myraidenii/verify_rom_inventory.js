'use strict';

// The inventory verifies exact binary archive/member identity and bounded
// decompression before the optional startup tool can stage any input.
const fs = require('node:fs');
const crypto = require('node:crypto');
const { readZip } = require('../shared/read_zip');

const imageLimit = 2 * 1024 * 1024;
const archiveLimit = 32 * 1024 * 1024;
const memberLimit = 15;
const simpleName = /^[A-Za-z0-9_.-]+(?![\s\S])/;
function requireValue(condition, message) {
    if (!condition) throw new Error(message);
}
function validName(name) {
    return typeof name === 'string' && simpleName.test(name) && !['.', '..'].includes(name);
}
function digest(bytes, algorithm) {
    return crypto.createHash(algorithm).update(bytes).digest('hex');
}
function verifyInventory(inventoryPath, archivePath) {
    const doc = JSON.parse(fs.readFileSync(inventoryPath, 'utf8').replace(/^\uFEFF/, ''));
    requireValue(doc && typeof doc === 'object', 'Empty inventory');
    requireValue(doc.schema === 'myraidenii-rom-inventory-v1', 'Unsupported inventory schema');
    const archive = doc.archive;
    requireValue(archive && typeof archive === 'object', 'Missing archive record');
    requireValue(Number.isInteger(archive.bytes) && archive.bytes > 0, 'Invalid archive length');
    requireValue(archive.bytes <= archiveLimit, 'Archive exceeds supported size');
    requireValue(typeof archive.sha256 === 'string' && /^[0-9a-f]{64}(?![\s\S])/.test(archive.sha256), 'Invalid archive SHA256');
    requireValue(Number.isInteger(archive.entry_count) && archive.entry_count > 0, 'Invalid archive entry count');
    requireValue(archive.entry_count <= memberLimit, 'Archive contains too many images');
    requireValue(Array.isArray(doc.runtime_images) && doc.runtime_images.length, 'Missing runtime image array');
    requireValue(Array.isArray(doc.extra_nonruntime_images), 'Invalid extra image array');
    const images = [...doc.runtime_images, ...doc.extra_nonruntime_images];
    const imageNames = new Set();
    for (const image of images) {
        requireValue(image, 'Null image record');
        requireValue(validName(image.name), 'Invalid image name');
        requireValue(Number.isInteger(image.bytes) && image.bytes >= 0, `Invalid image length: ${image.name}`);
        requireValue(image.bytes <= imageLimit, `Image exceeds supported ROM size: ${image.name}`);
        requireValue(typeof image.sha1 === 'string' && /^[0-9a-f]{40}(?![\s\S])/.test(image.sha1), `Invalid SHA1: ${image.name}`);
        requireValue(typeof image.sha256 === 'string' && /^[0-9a-f]{64}(?![\s\S])/.test(image.sha256), `Invalid SHA256: ${image.name}`);
        const key = image.name.toLowerCase();
        requireValue(!imageNames.has(key), `Duplicate inventory image: ${image.name}`);
        imageNames.add(key);
    }
    requireValue(images.length === archive.entry_count, 'Inventory entry count mismatch');

    const handle = fs.openSync(archivePath, 'r');
    let data;
    try {
        requireValue(fs.fstatSync(handle).size === archive.bytes, 'Archive length mismatch');
        data = Buffer.alloc(archive.bytes);
        let length = 0;
        while (length < data.length) {
            const count = fs.readSync(handle, data, length, data.length - length, length);
            requireValue(count, 'Archive length mismatch');
            length += count;
        }
        requireValue(fs.fstatSync(handle).size === archive.bytes, 'Archive length mismatch');
    } finally {
        fs.closeSync(handle);
    }
    const archiveHash = digest(data, 'sha256');
    requireValue(archiveHash === archive.sha256, 'Archive SHA256 mismatch');
    const entries = readZip(data);
    requireValue(entries.length === archive.entry_count, 'Archive entry count mismatch');
    const members = new Map();
    for (const entry of entries) {
        requireValue(validName(entry.name), 'Invalid archive member name');
        const key = entry.name.toLowerCase();
        requireValue(!members.has(key), `Duplicate archive member: ${entry.name}`);
        members.set(key, entry);
    }
    const contents = new Map();
    for (const image of images) {
        const entry = members.get(image.name.toLowerCase());
        requireValue(entry, `Missing image: ${image.name}`);
        requireValue(entry.name === image.name, `Image name case mismatch: ${image.name}`);
        requireValue(entry.size === image.bytes, `Image length mismatch: ${image.name}`);
        const bytes = entry.read(image.bytes);
        requireValue(digest(bytes, 'sha1') === image.sha1, `SHA1 mismatch: ${image.name}`);
        requireValue(digest(bytes, 'sha256') === image.sha256, `SHA256 mismatch: ${image.name}`);
        contents.set(image.name, bytes);
    }
    const summary = {
        marker: 'MYRAIDENII:ROM-INVENTORY:OK',
        archive_sha256: archiveHash,
        runtime_images: doc.runtime_images.length,
        extra_nonruntime_images: doc.extra_nonruntime_images.length
    };
    return { summary, inventory: doc, contents };
}

if (require.main === module) {
    try {
        const [inventory, archive, ...extra] = process.argv.slice(2);
        if (!inventory || !archive || extra.length) throw new Error('Usage: node verify_rom_inventory.js <inventory.json> <archive.zip>');
        console.log(JSON.stringify(verifyInventory(inventory, archive).summary));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
module.exports = { verifyInventory, digest };
