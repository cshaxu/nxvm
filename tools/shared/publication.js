'use strict';

// Only the delivery coordinator supplies the checked graph and receiver set.
// Keep new and old files in the journal volume. Hard links install without
// overwriting a receiver created between the backup and install operations.
const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');
const sha = data => createHash('sha256').update(data).digest('hex');
const hash = file => sha(fs.readFileSync(file));

function inspect(file, arch, whp, start, end) {
    const data = fs.readFileSync(file);
    const pe = data.readUInt32LE(60);
    const wide = arch === 'x64';
    if ((!wide && arch !== 'x86') || data.readUInt16LE() !== 0x5a4d ||
        data.readUInt32LE(pe) !== 0x4550 || data.readUInt16LE(pe + 4) !== (wide ? 34404 : 332) ||
        data.readUInt16LE(pe + 24) !== (wide ? 523 : 267) ||
        data.includes('WHvRunVirtualProcessor') !== whp)
        throw new Error('Wrong PE or backend: ' + file);
    const match = data.toString('latin1').match(/([A-Z][a-z]{2} [ \d]\d 20\d\d \d\d:\d\d:\d\d)\0/);
    const stamp = match && Date.parse(match[1]);
    if (!data.includes('%s\n\nBuilt on %s\n\n\0') || !(stamp > 0 && stamp >= Math.floor(start / 1000) * 1000 && stamp <= end))
        throw new Error('Missing or stale App stamp: ' + file);
    return { stamp, digest: sha(data) };
}

function verify(rows, published) {
    for (const { source, target, digest } of rows) {
        if (hash(source) !== digest) throw new Error('Stale candidate: ' + source);
        if (published && hash(target) !== digest) throw new Error('Stale release: ' + target);
    }
}

function sameFile(a, b) {
    const x = fs.statSync(a, { bigint: true });
    const y = fs.statSync(b, { bigint: true });
    return x.dev === y.dev && x.ino === y.ino;
}

function rollback(dir, targets) {
    const journal = JSON.parse(fs.readFileSync(path.join(dir, 'journal.json')));
    const conflicts = [];
    for (const [i, { target, original, digest }] of [...journal.entries()].reverse()) {
        if (!targets.includes(target)) throw new Error('Unexpected receiver: ' + target);
        const old = path.join(dir, i + '.old');
        const staged = path.join(dir, i + '.new');
        if (fs.existsSync(target) && sameFile(target, staged) && hash(target) === digest)
            fs.unlinkSync(target);
        if (fs.existsSync(old) && !fs.existsSync(target)) fs.linkSync(old, target);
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
        if (!/\.exe$/i.test(target) || fs.realpathSync(path.dirname(target)).toLowerCase() !==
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
                fs.renameSync(target, old);
                if (hash(old) !== original) throw new Error('Receiver changed: ' + target);
            }
            fs.linkSync(path.join(dir, i + '.new'), target);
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

module.exports = { inspect, hash, verify, publish, rollback };
