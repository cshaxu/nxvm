'use strict';

// ZIP metadata supplies names, DOS attributes and timestamps to the tools.
// Read members in memory without extracting archive paths to the host.
const { inflateRawSync } = require('node:zlib');

function readZip(data) {
    if (data.length < 22) throw new Error('ZIP directory not found');
    let end = data.length - 22;
    const first = Math.max(0, end - 65535);
    while (end >= first && (data.readUInt32LE(end) !== 0x06054b50 ||
           end + 22 + data.readUInt16LE(end + 20) !== data.length)) end--;
    if (end < first) throw new Error('ZIP directory not found');
    const count = data.readUInt16LE(end + 10);
    const directory = data.readUInt32LE(end + 16);
    if (data.readUInt32LE(end + 4) || count !== data.readUInt16LE(end + 8) ||
        count === 0xffff || directory + data.readUInt32LE(end + 12) !== end) {
        throw new Error('Unsupported ZIP directory');
    }

    const entries = [];
    let cursor = directory;
    for (let index = 0; index < count; index++) {
        if (cursor + 46 > end || data.readUInt32LE(cursor) !== 0x02014b50) {
            throw new Error('Invalid ZIP member header');
        }
        const flags = data.readUInt16LE(cursor + 8);
        const method = data.readUInt16LE(cursor + 10);
        const time = data.readUInt16LE(cursor + 12);
        const date = data.readUInt16LE(cursor + 14);
        const crc = data.readUInt32LE(cursor + 16);
        const packed = data.readUInt32LE(cursor + 20);
        const size = data.readUInt32LE(cursor + 24);
        const nameLength = data.readUInt16LE(cursor + 28);
        const attributes = data.readUInt32LE(cursor + 38);
        const header = data.readUInt32LE(cursor + 42);
        const name = data.toString('utf8', cursor + 46, cursor + 46 + nameLength);
        cursor += 46 + nameLength + data.readUInt16LE(cursor + 30) + data.readUInt16LE(cursor + 32);
        if (cursor > end) throw new Error('Truncated ZIP member');

        function read(maximum = size) {
            if (flags & 1 || header + 30 > directory || data.readUInt32LE(header) !== 0x04034b50) {
                throw new Error(`Invalid or encrypted ZIP member: ${name}`);
            }
            const start = header + 30 + data.readUInt16LE(header + 26) + data.readUInt16LE(header + 28);
            if (start + packed > directory) throw new Error(`Truncated ZIP member: ${name}`);
            const bytes = data.subarray(start, start + packed);
            if (method !== 0 && method !== 8) throw new Error(`Unsupported ZIP compression: ${name}`);
            let contents;
            try {
                contents = method === 0 ? bytes : inflateRawSync(bytes, { maxOutputLength: maximum + 1 });
            } catch (error) {
                if (error.code === 'ERR_BUFFER_TOO_LARGE') {
                    throw new Error(`Image expands beyond declared length: ${name}`);
                }
                throw error;
            }
            if (contents.length > maximum) throw new Error(`Image expands beyond declared length: ${name}`);
            if (contents.length !== size) throw new Error(`ZIP member length mismatch: ${name}`);
            return contents;
        }

        entries.push({ name, attributes, size, time, date, crc, read });
    }
    if (cursor !== end) throw new Error('ZIP directory length mismatch');
    return entries;
}

module.exports = { readZip };
