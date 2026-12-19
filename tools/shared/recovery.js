'use strict';

// Recovery is scoped to a single staged publication. Never trust a failed
// suite as a pass. Reconcile completed leaf receipts with the current plan.
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const { createHash } = require('node:crypto');
const { hash } = require('./publication.js');
const { reconcile } = require('./coverage.js');
const digest = data => createHash('sha256').update(JSON.stringify(data)).digest('hex');

function stream(file) {
    const h = createHash('sha256');
    const buf = Buffer.allocUnsafe(1024 * 1024);
    const fd = fs.openSync(file, 'r');
    try {
        let n;
        while ((n = fs.readSync(fd, buf))) h.update(buf.subarray(0, n));
        return h.digest('hex');
    } finally {
        fs.closeSync(fd);
    }
}

function media(owner) {
    const folders = { mynes: 'roms-mynes', myraidenii: 'media-myraidenii' };
    const root = path.resolve('../nxvm-assets', folders[owner] || 'media-nxvm');
    const files = fs.existsSync(root) ? fs.readdirSync(root, { recursive: true })
        .map(name => path.join(root, name)).filter(file => fs.statSync(file).isFile()) : [];
    if (owner === 'runos') files.push('assets/runos/dos.vhd',
        process.env.RUNOS_SP2_VHD || 'assets/runos/installed.vhd');
    return digest(files.sort().map(f => [f, fs.existsSync(f) ? stream(f) : null]));
}

function completed(source, row, key) {
    const base = path.join(source, row.task);
    try {
        const record = JSON.parse(fs.readFileSync(base + '.json'));
        if (record.rc !== 0 || record.error || record.name !== row.task ||
            record.sha256 !== hash(base + '.log') || record.junit !== hash(base + '.xml') ||
            hash(base + '.json') !== key.receipt) return false;
        reconcile(row.expected, fs.readFileSync(base + '.xml'), fs.readFileSync(base + '.log', 'utf8'));
        return true;
    } catch {
        return false;
    }
}

function session(dir, source, publication, requests, registrations, jobs, tools) {
    // The launcher changes its invocation ID for every command. Do not
    // expose it to workers or let it invalidate independent invocations.
    delete process.env.CODEX_TOOL_CALL_ID;
    const system = digest([os.hostname(), os.release(), os.arch(), process.version, jobs,
        Object.entries(process.env).sort(), tools.map(file => [file, hash(file)])]);
    const ledger = { publication, system, tasks: {} };
    const prior = source && JSON.parse(fs.readFileSync(path.join(source, 'progress.json')));
    if (prior && prior.publication !== publication) throw Error('Different release for continuation');
    const cache = new Map();
    const once = (file, load) => {
        if (!cache.has(file)) cache.set(file, load());
        return cache.get(file);
    };
    function identity(row) {
        const tests = row.expected.map(n => registrations.get(row.id).get(n));
        const binaries = new Set();
        for (const test of tests) {
            for (const f of test.command)
                if (path.isAbsolute(f) && /\.(exe|dll|sys|rom|ini|cmos|img|bin)$/i.test(f) && fs.existsSync(f))
                    binaries.add(f);
        }
        const extra = row.group === 'integration' ? once(row.owner, () => media(row.owner)) : '';
        return digest([row, tests, extra, [...binaries].map(f => [f, once(f, () => stream(f))])]);
    }
    for (const row of requests) {
        const input = identity(row);
        const old = prior?.tasks[row.task];
        const current = ledger.tasks[row.task] = { input };
        if (old?.receipt && prior.system === system && old.input === input &&
            completed(source, row, old)) {
            current.from = path.basename(source);
            for (const suffix of ['.json', '.xml', '.txt', '.log'])
                fs.copyFileSync(path.join(source, row.task + suffix), path.join(dir, row.task + suffix),
                    fs.constants.COPYFILE_EXCL);
            current.receipt = old.receipt;
        }
    }
    return {
        needs: row => !ledger.tasks[row.task].from,
        done: row => { ledger.tasks[row.task].receipt = hash(path.join(dir, row.task + '.json')); },
        save: () => fs.writeFileSync(path.join(dir, 'progress.json'), JSON.stringify(ledger))
    };
}

module.exports = { completed, session };
