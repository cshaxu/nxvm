'use strict';

const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { hash, inspect, verify, publish, rollback } = require('../../tools/shared/publication.js');
const root = fs.mkdtempSync(path.resolve(__dirname, '../../build/publication-'));
const file = name => path.join(root, name);
const put = (name, content) => fs.writeFileSync(file(name), content);
const read = name => fs.readFileSync(file(name), 'utf8');
try {
    put('a.ini', 'config');
    put('media.img', 'media');
    put('a.exe', 'old');
    put('new', 'candidate');
    const rows = ['a.exe', 'b.exe'].map(name => ({
        source: file('new'), target: file(name), digest: hash(file('new'))
    }));
    const link = fs.linkSync;
    try {
        fs.linkSync = (source, target) => {
            if (target === file('b.exe')) throw new Error('injected failure');
            link(source, target);
        };
        assert.throws(() => publish(file('failure'), rows), /injected/);
    } finally {
        fs.linkSync = link;
    }
    assert.equal(read('a.exe'), 'old');
    assert(!fs.existsSync(file('b.exe')));
    publish(file('success'), rows);
    verify(rows, true);
    fs.unlinkSync(file('b.exe'));
    publish(file('repair'), rows);
    verify(rows, true);
    fs.unlinkSync(file('a.exe'));
    put('a.exe', 'other writer');
    assert.throws(() => verify(rows, true), /Stale release/);
    fs.unlinkSync(file('success/complete'));
    assert.throws(() => rollback(file('success'), rows.map(row => row.target)), /conflicts/);
    assert.equal(read('a.exe'), 'other writer');
    assert.equal(read('success/0.old'), 'old');
    put('new', 'changed');
    assert.throws(() => verify(rows, false), /Stale candidate/);
    assert.throws(() => publish(file('stale'), rows), /Changed candidate/);
    assert.throws(() => publish(file('bad'), [{ ...rows[0], target: file('a.ini') }]), /Unsafe/);
    assert.equal(read('a.ini'), 'config');
    assert.equal(read('media.img'), 'media');
    const pe = Buffer.alloc(256);
    pe.write('MZ');
    pe.writeUInt32LE(64, 60);
    pe.write('PE', 64);
    pe.writeUInt16LE(332, 68);
    pe.writeUInt16LE(267, 88);
    pe.write('Jan  2 2026 10:15:30\0%s\n\nBuilt on %s\n\n\0', 100);
    put('stub', pe);
    inspect(file('stub'), 'x86', false, 0, 2e12);
    assert.throws(() => inspect(file('stub'), 'x64', false, 0, 2e12), /Wrong PE/);
    assert.throws(() => inspect(file('stub'), 'x86', false, 2e12, 3e12), /stale/);
} finally {
    fs.rmSync(root, { recursive: true });
}
