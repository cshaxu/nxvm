'use strict';

// Only the delivery coordinator supplies the checked graph and receiver set.
// Journal and staged bytes stay on the configured volume. Install only
// into vacant receiver names. Recovery checks identity as well as content.
const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');
const sha = data => createHash('sha256').update(data).digest('hex');
const hash = file => sha(fs.readFileSync(file));

const abi = fs.readFileSync(path.join(__dirname, '../../src/exe-nxvm/nxvm_backend_interface.h'), 'utf8')
    .match(/^#define NXVM_BACKEND_ABI "(\d+(?:\.\d+){3})"$/m)?.[1];
if (!abi) throw Error('Missing four-part NXVM ABI');

function inspect(file, arch, whp, start, end) {
    const data = fs.readFileSync(file);
    const pe = data.readUInt32LE(60);
    const wide = arch === 'x64';
    if ((!wide && arch !== 'x86') || data.readUInt16LE() !== 0x5a4d ||
        data.readUInt32LE(pe) !== 0x4550 || data.readUInt16LE(pe + 4) !== (wide ? 34404 : 332) ||
        data.readUInt16LE(pe + 24) !== (wide ? 523 : 267) ||
        data.includes('WHvRunVirtualProcessor') !== whp)
        throw new Error('Wrong PE or backend: ' + file);
    if (!data.includes(abi + '\0')) throw Error('Wrong NXVM ABI in ' + file + ', expected ' + abi);
    const match = data.toString('latin1').match(/([A-Z][a-z]{2} [ \d]\d 20\d\d \d\d:\d\d:\d\d)\0/);
    const stamp = match && Date.parse(match[1]);
    const dll = file.endsWith('.dll');
    if (Boolean(data.readUInt16LE(pe + 22) & 0x2000) !== dll ||
        !data.includes(dll ? 'nxvm_backend_query\0' : '%s\n\nBuilt on %s\n\n\0') || !(stamp > 0 && stamp >= Math.floor(start / 1000) * 1000 && stamp <= end))
        throw new Error('Missing or stale App stamp: ' + file);
    return { stamp, digest: sha(data) };
}

function verify(rows, published) {
    for (const { source, target, digest } of rows) {
        if (hash(source) !== digest) throw new Error('Stale candidate: ' + source);
        if (published && hash(target) !== digest) throw new Error('Stale release: ' + target);
    }
}

function identity(file) {
    const item = fs.lstatSync(file, { bigint: true });
    if (!item.isFile()) throw Error('Unsafe receiver: ' + file);
    return item.dev + '/' + item.ino;
}

function install(source, target, marker) {
    try {
        fs.linkSync(source, target);
    } catch (error) {
        if (error.code !== 'EXDEV') throw error;
        fs.copyFileSync(source, target, fs.constants.COPYFILE_EXCL);
        if (marker) fs.writeFileSync(marker, identity(target), { flag: 'wx', flush: true });
    }
}

function backup(target, old, original) {
    const before = identity(target);
    fs.copyFileSync(target, old, fs.constants.COPYFILE_EXCL);
    if (hash(old) !== original || hash(target) !== original || identity(target) !== before)
        throw Error('Receiver changed: ' + target);
    fs.unlinkSync(target);
}

function rollback(dir, targets) {
    const journal = JSON.parse(fs.readFileSync(path.join(dir, 'journal.json')));
    const conflicts = [];
    for (const [i, { target, original, digest }] of [...journal.entries()].reverse()) {
        if (!targets.includes(target)) throw new Error('Unexpected receiver: ' + target);
        const old = path.join(dir, i + '.old');
        const staged = path.join(dir, i + '.new');
        const marker = path.join(dir, i + '.installed');
        const expected = fs.existsSync(marker) ? fs.readFileSync(marker, 'utf8') : identity(staged);
        if (fs.existsSync(target) && identity(target) === expected && hash(target) === digest)
            fs.unlinkSync(target);
        if (fs.existsSync(old) && !fs.existsSync(target) && hash(old) === original)
            install(old, target);
        if ((fs.existsSync(target) ? hash(target) : null) !== original) conflicts.push(target);
    }
    if (conflicts.length) throw new Error('Preserved conflicts and backups in ' + dir + ': ' + conflicts);
    fs.writeFileSync(path.join(dir, 'rolled-back'), '', { flag: 'wx' });
}

function publish(dir, rows) {
    fs.mkdirSync(dir);
    // Fail before moving any receiver if this account cannot create links.
    const probe = path.join(dir, 'probe');
    fs.writeFileSync(probe, '');
    fs.linkSync(probe, probe + '.link');
    const targets = rows.map(row => row.target);
    if (!rows.length || new Set(targets.map(s => s.toLowerCase())).size !== rows.length)
        throw new Error('Empty or duplicate release');
    const journal = rows.map(({ source, target, digest }, i) => {
        const start = performance.now();
        if (!/\.(exe|dll)$/i.test(target) || fs.realpathSync(path.dirname(target)).toLowerCase() !==
            path.resolve(path.dirname(target)).toLowerCase() ||
            (fs.existsSync(target) && !fs.lstatSync(target).isFile()))
            throw new Error('Unsafe receiver: ' + target);
        const staged = path.join(dir, i + '.new');
        fs.copyFileSync(source, staged, fs.constants.COPYFILE_EXCL);
        if (hash(staged) !== digest) throw new Error('Changed candidate: ' + source);
        return { target, digest, original: fs.existsSync(target) ? hash(target) : null,
            stagingMs: performance.now() - start };
    });
    fs.writeFileSync(path.join(dir, 'journal.json'), JSON.stringify(journal), { flag: 'wx', flush: true });
    try {
        for (const [i, { target, original, digest }] of journal.entries()) {
            if (original === digest) continue;
            const start = performance.now();
            if (original !== null) {
                const old = path.join(dir, i + '.old');
                backup(target, old, original);
            }
            install(path.join(dir, i + '.new'), target, path.join(dir, i + '.installed'));
            journal[i].installMs = performance.now() - start;
            console.log('Installed', target, digest);
        }
        verify(rows, true);
        fs.writeFileSync(path.join(dir, 'timings.json'), JSON.stringify(journal));
        fs.writeFileSync(path.join(dir, 'complete'), '', { flag: 'wx' });
    } catch (error) {
        rollback(dir, targets);
        throw error;
    }
}

module.exports = { abi, inspect, hash, verify, publish, rollback };
