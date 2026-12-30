'use strict';

const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { hash, inspect, verify, publish, rollback } = require('../../tools/shared/publication.js');
const { proofKey } = require('../../tools/shared/candidates.js');
const recipe = { id: 'x64-default', filename: 'pc110whp.dll', digest: 'entry',
    commands: 'compile and link', wiring: ['stamp'], tools: 'compiler', verifier: 'verifier' };
const key = proofKey(recipe);
for (const field of Object.keys(recipe))
    assert.notEqual(proofKey({ ...recipe, [field]: 'changed' }), key);
assert.equal(proofKey(JSON.parse(JSON.stringify(recipe))), key);
const root = require('../../tools/shared/workspace.js').fixture('publication');
const file = name => path.join(root, name);
const put = (name, content) => fs.writeFileSync(file(name), content);
const read = name => fs.readFileSync(file(name), 'utf8');
try {
    const { verifyCompilerPolicy } = require('../../tools/shared/candidates.js');
    assert.throws(() => verifyCompilerPolicy(path.resolve('build/.ninja/experiments/x64')), /PGO/);
    put('CMakeCache.txt', 'REPOSITORY_CORE_PGO_DIRECTORY:PATH=old');
    put('build.ninja', '  FLAGS = -O3 -flto=auto');
    assert.throws(() => verifyCompilerPolicy(root), /PGO/);
    put('CMakeCache.txt', '');
    verifyCompilerPolicy(root);
    for (const flag of ['-fprofile-generate=tmp', '-fprofile-use=tmp', '-fauto-profile']) {
        put('build.ninja', '  FLAGS = -O3 ' + flag);
        assert.throws(() => verifyCompilerPolicy(root), /PGO/);
    }
    put('a.ini', 'config');
    put('media.img', 'media');
    put('a.exe', 'old');
    put('new', 'candidate');
    const rows = ['a.exe', 'b.dll'].map(name => ({
        source: file('new'), target: file(name), digest: hash(file('new'))
    }));
    const link = fs.linkSync;
    try {
        fs.linkSync = (source, target) => {
            if (target === file('b.dll')) throw new Error('injected failure');
            link(source, target);
        };
        assert.throws(() => publish(file('failure'), rows), /injected/);
        assert.throws(() => publish(file('second-failure'), rows), /injected/);
    } finally {
        fs.linkSync = link;
    }
    assert.equal(read('a.exe'), 'old');
    assert(!fs.existsSync(file('b.dll')));
    // Exercise the cross-volume path without creating a second scratch root.
    try {
        fs.linkSync = (source, target) => {
            if (target === file('b.dll')) throw Error('second receiver failed');
            if (target === file('a.exe')) throw Object.assign(Error('volume'), { code: 'EXDEV' });
            link(source, target);
        };
        assert.throws(() => publish(file('volumes'), rows), /second receiver/);
        assert.equal(read('a.exe'), 'old');
        assert(!fs.existsSync(file('b.dll')));
        assert(fs.existsSync(file('volumes/0.installed')));
    } finally {
        fs.linkSync = link;
    }
    // Interruption after one receiver was installed, before the next move.
    const interrupted = file('interrupted');
    fs.mkdirSync(interrupted);
    const journal = rows.map((row, i) => {
        const original = i === 0 ? hash(row.target) : null;
        fs.copyFileSync(row.source, path.join(interrupted, i + '.new'));
        return { ...row, original };
    });
    fs.writeFileSync(path.join(interrupted, 'journal.json'), JSON.stringify(journal));
    fs.renameSync(file('a.exe'), path.join(interrupted, '0.old'));
    fs.linkSync(path.join(interrupted, '0.new'), file('a.exe'));
    rollback(interrupted, rows.map(row => row.target));
    assert.equal(read('a.exe'), 'old');
    assert(!fs.existsSync(file('b.dll')));
    publish(file('success'), rows);
    verify(rows, true);
    fs.unlinkSync(file('b.dll'));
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
    assert.throws(() => inspect(file('stub'), 'x86', false, 0, 2e12), /Wrong NXVM ABI/);
    pe.write(require('../../tools/shared/publication.js').abi + '\0', 200);
    put('stub', pe);
    inspect(file('stub'), 'x86', false, 0, 2e12);
    assert.throws(() => inspect(file('stub'), 'x64', false, 0, 2e12), /Wrong PE/);
    assert.throws(() => inspect(file('stub'), 'x86', false, 2e12, 3e12), /stale/);
    pe.writeUInt16LE(0x2000, 86);
    put('probe.dll', pe);
    assert.throws(() => inspect(file('probe.dll'), 'x86', false, 0, 2e12), /stale/);
    pe.write('nxvm_backend_query\0', 160);
    put('probe.dll', pe);
    inspect(file('probe.dll'), 'x86', false, 0, 2e12);
} finally {
    fs.rmSync(root, { recursive: true });
}
