'use strict';

// Preserve Windows reparse-point refusal and structured all-target preflight.
// Node's lstat covers symlinks/junctions. CMD's L attribute covers other tags.
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const { spawnSync } = require('node:child_process');
const repository = path.resolve(__dirname, '../..');
const temp = require('./temp.js');
const persistent = new Set(['.ccache', '.ninja', '.tools', 'archive', '.qualification-lock']);
const sensitive = /^\.(ini|cfg|conf|toml|yaml|yml|rom|bin|nes|mns|sav|img|ima|iso|dsk|vhdx?|vdi|vmdk|qcow2|raw|flp|pdf|zip|7z|tar)$/i;
const lower = value => value.toLowerCase();
const reservedDevice = /^(con|prn|aux|nul|com[1-9\u00b9\u00b2\u00b3]|lpt[1-9\u00b9\u00b2\u00b3])(?:[ .]|$)/i;
function reject(message) { throw new Error(message); }
function exists(file) { return fs.lstatSync(file, { throwIfNoEntry: false }) !== undefined; }

function argumentsFrom(args) {
    const targets = [];
    const reviewed = new Map();
    let testOutput = false;
    let apply = false;
    let tasksExited = false;
    let requireClean = false;
    for (let i = 0; i < args.length; i++) {
        const arg = args[i];
        if (arg === '--apply') apply = true;
        else if (arg === '--test-output') testOutput = true;
        else if (arg === '--tasks-exited') tasksExited = true;
        else if (arg === '--require-clean') requireClean = true;
        else if (arg === '--reviewed') {
            const [digest, ...components] = (args[++i] || '').split('=');
            const name = components.join('=').replaceAll('\\', '/');
            if (!/^[a-f\d]{64}$/i.test(digest) || !name) reject('Use --reviewed SHA256=build-relative-file');
            reviewed.set(lower(name), lower(digest));
        } else if (arg.startsWith('--')) reject(`Unknown option: ${arg}`);
        else targets.push(arg);
    }
    if (!targets.length) reject('Select at least one build-relative target');
    if (apply && !tasksExited) reject('Apply requires verification of task exit and --tasks-exited acknowledgement');
    return { targets, reviewed, apply, requireClean, testOutput };
}

// List only non-reparse entries. Paths are delayed environment values,
// never CMD source. Check only paths we will traverse. Unrelated siblings
// can appear or disappear while other jobs create their workspaces.
function checkDirectories(dirs, checked) {
    const pending = dirs.filter(d => !checked.has(d));
    for (let i = 0; i < pending.length; i += 48) {
        const batch = pending.slice(i, i + 48);
        const env = { ...process.env };
        const script = batch.map((dir, n) => {
            env['NXVM_DIR_' + n] = dir.replace(/\\$/, '');
            return 'dir /b /a:-l "!NXVM_DIR_' + n + '!\\*" 2>nul & echo :';
        }).join('& ');
        const result = spawnSync('cmd.exe', ['/d', '/u', '/v:on', '/c', script],
            { env, windowsVerbatimArguments: true, windowsHide: true, encoding: 'utf16le' });
        if (result.error || result.status !== 0) reject('Cannot inspect Windows directories');
        const lists = result.stdout.split(/^:\r?\n/m);
        if (lists.pop() !== '' || lists.length !== batch.length) reject('Incomplete directory scan');
        batch.forEach((dir, index) => {
            checked.set(dir, new Set(lists[index].split(/\r?\n/)));
        });
    }
}

function checkLink(file, item, checked) {
    if (item.isSymbolicLink()) reject('Refusing link/junction: ' + file);
    if (process.platform !== 'win32') return;
    const parent = path.dirname(file);
    if (!checked.has(parent)) checkDirectories([parent], checked);
    if (!checked.get(parent).has(path.basename(file))) reject('Refusing link/junction: ' + file);
}

// Legacy test leftovers only. Never authorize a tree or an arbitrary
// build output by digest. Every selected file also needs byte review.
function runtimeFile(name) {
    const file = name.replace(/^\.ninja\/[^/]+\//, '');
    return /^test-app-[\w-]+\/[\w-]+\.(nes|mns)$/.test(file) ||
        /^app-[\w-]+\/test\/lease-[\da-zA-Z]{6}\/(test disk\.vhd|[\w-]+\.(bin|ini|exe))$/.test(file) ||
        /^test\/[\w-]+-firmware-(build|embedding)\/(invalid\/[\w-]+\.asm|[\w-]+\.(rom|c))$/.test(file) ||
        /^(?:[\w.-]+\/)*Testing\/Temporary\/LastTests?(Failed)?\.log(?:\.tmp[\da-f]+)?$/.test(file);
}

function inspect(file, reviewed, checked, build, runtime = false) {
    const item = fs.lstatSync(file);
    checkLink(file, item, checked);
    if (['.git', '.gitmodules', '.gitconfig'].includes(lower(path.basename(file))) ||
        (item.isDirectory() && exists(path.join(file, 'HEAD')) && exists(path.join(file, 'objects')))) {
        reject(`Refusing Git data: ${file}`);
    }
    if (runtime && (!item.isFile() || item.nlink !== 1)) reject('Expected a single test file');
    if (item.isDirectory()) {
        let bytes = 0;
        let files = 0;
        const entries = fs.readdirSync(file, { withFileTypes: true });
        // Verify directory entries before batching scans of their children.
        if (process.platform === 'win32') {
            const children = [];
            for (const entry of entries) {
                if (!entry.isDirectory()) continue;
                const child = path.join(file, entry.name);
                checkLink(child, entry, checked);
                children.push(child);
            }
            checkDirectories(children, checked);
        }
        for (const { name } of entries) {
            const child = inspect(path.join(file, name), reviewed, checked, build);
            bytes += child.bytes;
            files += child.files;
        }
        return { bytes, files };
    }
    if (runtime || sensitive.test(path.extname(file))) {
        const key = path.relative(build, file).split(path.sep).join('/');
        const expected = reviewed.get(lower(key));
        if (!expected || crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex') !== expected) {
            reject(`Unreviewed config/media/research/archive: ${key}`);
        }
    }
    return { bytes: item.size, files: 1 };
}

// Only settled evidence in archive is eligible. Never follow historical
// absolute paths for removal. A full App acceptance still needs its base.
const runId = /^run-[a-f0-9]{8}(?:-[a-f0-9]{4}){3}-[a-f0-9]{12}$/;
const readJson = file => JSON.parse(fs.readFileSync(file, 'utf8'));

function acceptanceChain(records) {
    const chain = [];
    let index = 0;
    for (;;) {
        const current = records[index];
        chain.push(current);
        if (!current.layers.length) return chain;
        do { index++; } while (index < records.length && records[index].head !== current.baseline);
        if (index === records.length) reject('Incomplete App acceptance chain');
    }
}

function retainedRuns(base) {
    const { recordPath } = require('./baseline.js');
    if (!base.reliable) reject('No verified baseline for archive cleanup');
    const key = recordPath();
    if (path.dirname(key) !== path.join(temp.archive, 'accepted')) reject('Fixture ledger');
    const records = readJson(key).records;
    if (records[0].head !== base.baseline || base.record !== records[0].digest) reject('Latest acceptance unavailable');
    const keep = new Set();
    const pin = file => {
        const id = path.basename(path.dirname(file));
        if (!runId.test(id) || path.resolve(file) !== path.join(temp.root, id, 'receipt.json'))
            reject('Unexpected evidence location');
        keep.add(id);
    };
    const ledger = path.dirname(key);
    for (const name of fs.readdirSync(ledger)) {
        const file = path.join(ledger, name);
        if (file === key) continue;
        const other = readJson(file);
        if (name.endsWith('.pending')) pin(other.file);
        else for (const record of other.records) pin(record.file);
    }
    for (const record of acceptanceChain(records)) pin(record.file);
    // Follow publication, resume, build, review and commit edges. The base
    // explanation in a repository-wide run is historical, not an input.
    for (const id of keep) {
        const proof = readJson(temp.evidence(path.join(temp.root, id, 'receipt.json')));
        const state = proof.state;
        for (const child of [proof.publication, proof.commit, ...(proof.rest || []),
            state?.acceptance?.test, path.basename(state?.build || '')])
            if (runId.test(child)) keep.add(child);
    }
    return { keep, cutoff: readJson(temp.evidence(records[0].file)).started, key, records };
}

// validateRoot already scans the entire workspace for Win32 reparse points.
// Only known generated evidence may expire without an explicit digest review.
function evidenceSize(dir) {
    let bytes = 0, files = 0;
    for (const item of fs.readdirSync(dir, { recursive: true, withFileTypes: true })) {
        const file = path.join(item.parentPath, item.name);
        const name = path.relative(dir, file).replaceAll('\\', '/');
        if (item.isDirectory()) {
            if (!/^(x64|x86|release|previous-lock|system-commandline-sentinel-files)$/.test(name)) return;
            continue;
        }
        if (!item.isFile() || !(
            /^(x64\/|x86\/)?[\w.-]+[.](log|json|jsonl|txt|xml|sentinel)$/.test(name) ||
            /^(x64\/|x86\/)?x(64|86)-[\w.-]+-[a-f0-9]{64}[.](exe|dll)$/.test(name) ||
            /^release\/(\d+[.](old|new|installed)|probe([.]link)?|complete|rolled-back|journal[.]json|timings[.]json)$/.test(name) ||
            /^(previous-lock\/owner[.]json|fixtures[.]cmake|system-commandline-sentinel-files\/dotnet-suggest-registration-git-credential-manager, .+)$/.test(name)
        )) return;
        const stat = fs.lstatSync(file);
        if (stat.nlink !== 1) {
            if (stat.nlink !== 2 || stat.size || !['release/probe', 'release/probe.link'].includes(name)) return;
            const pair = fs.lstatSync(path.join(dir, name.endsWith('.link') ? 'release/probe' : 'release/probe.link'), { bigint: true });
            if (pair.ino !== fs.lstatSync(file, { bigint: true }).ino) return;
        }
        bytes += stat.size;
        files++;
    }
    return { bytes, files };
}

function archivePlan(archive, keep, cutoff) {
    const targets = [];
    for (const id of fs.readdirSync(archive).sort()) {
        if (!runId.test(id) || keep.has(id)) continue;
        const dir = path.join(archive, id);
        const file = path.join(dir, 'receipt.json');
        if (!exists(file)) continue;
        const proof = readJson(file);
        if (![0, 1].includes(proof.rc) || !['test', 'delivery'].includes(proof.entry) ||
            !Number.isFinite(proof.started) || proof.started > cutoff) continue;
        const release = path.join(dir, 'release');
        if (exists(release) && !['complete', 'rolled-back'].some(n => exists(path.join(release, n))))
            reject('Unsettled publication: ' + id);
        const size = evidenceSize(dir);
        if (size) targets.push({ id, ...size });
    }
    return targets;
}

// Caller holds the workspace lease and has checked the root for reparse points.
function expireArchive(apply, report, automatic = false) {
    const baseline = require('./baseline.js');
    const base = baseline.selectBase();
    if (automatic && !base.reliable) return;
    const { keep, cutoff, key, records } = retainedRuns(base);
    const plans = archivePlan(temp.archive, keep, cutoff);
    if (apply) {
        const retained = records.filter(r => keep.has(path.basename(path.dirname(r.file))));
        if (retained.length !== records.length) baseline.saveRecords(key, retained);
    }
    for (const row of plans) {
        if (apply) fs.rmSync(path.join(temp.archive, row.id), { recursive: true });
        report({ ...row, deleted: apply });
    }
}

function pruneArchive(args, report, finish) {
    const apply = args.length === 2 && args[0] === '--tasks-exited' && args[1] === '--apply';
    if (args.length && !apply) reject('Expected --prune-archive [--tasks-exited --apply]');
    const lock = path.join(temp.root, '.qualification-lock');
    if (!fs.lstatSync(temp.root).isDirectory()) reject('Invalid workspace');
    fs.mkdirSync(lock);
    try {
        fs.writeFileSync(path.join(lock, 'owner.json'), JSON.stringify({ pid: process.pid, dir: temp.archive }));
        temp.validateRoot();
        if (finish) temp.finish(finish);
        expireArchive(apply, report, !!finish);
        if (finish) temp.reportRemaining();
    } finally {
        fs.rmSync(path.join(lock, 'owner.json'), { force: true });
        fs.rmdirSync(lock);
    }
}

function clearBuild(args, report = row => console.log(JSON.stringify(row)), cache = path.join(repository, 'build')) {
    if (args.length === 1 && args[0] === '--inspect-graphs') {
        temp.check();
        return report(temp.graphs());
    }
    if (args[0] === '--prune-archive') return pruneArchive(args.slice(1), report);
    if (args[0] === '--finish') {
        if (args[1] !== '--tasks-exited' || args[2] !== '--apply') reject('Expected --finish --tasks-exited --apply [--graphs=SHA256] [run IDs]');
        return pruneArchive(['--tasks-exited', '--apply'], report, args.slice(3));
    }
    if (args[0] === '--verify-slot') {
        if (args.length !== 2) reject('Expected one current slot');
        const root = path.resolve(temp.root, args[1]);
        require('./workspace.js').verifySlot(root);
        report({ Clean: path.relative(temp.root, root) });
        return;
    }
    const checked = new Map();
    const { targets, reviewed, apply, requireClean, testOutput } = argumentsFrom(args);
    const build = testOutput ? cache : temp.root;
    const selections = targets.map(target => {
        const parts = target.split(/[\\/]/);
        if (!target.trim() || path.isAbsolute(target) || /[:*?~]/.test(target) ||
            parts.some(part => !part || /[. ]$/.test(part) || reservedDevice.test(part))) reject(`Refusing nonliteral build-relative target: ${target}`);
        if (lower(parts[0]).startsWith('run-')) reject('Use --finish for receipts');
        if (lower(parts[0]) === 'current') reject('Use --verify-slot for managed workspaces');
        const runtime = testOutput && parts[0] === '.ninja' && runtimeFile(parts.join('/'));
        if ((testOutput || persistent.has(lower(parts[0]))) && !runtime) reject(`Refusing persistent cache: ${target}`);
        return { target, parts, runtime };
    });
    checkLink(repository, fs.lstatSync(repository), checked);
    const buildItem = fs.lstatSync(build);
    checkLink(build, buildItem, checked);
    if (!buildItem.isDirectory()) reject('Repository build directory does not exist');
    for (const name of persistent) {
        const file = path.join(build, name);
        if (exists(file)) checkLink(file, fs.lstatSync(file), checked);
    }
    const plans = new Map();
    for (const { target, parts, runtime } of selections) {
        const file = path.join(build, ...parts);
        let ancestor = build;
        for (const part of parts.slice(0, -1)) {
            ancestor = path.join(ancestor, part);
            checkLink(ancestor, fs.lstatSync(ancestor), checked);
        }
        const key = lower(file);
        if (plans.has(key)) reject(`Overlapping targets: ${target}`);
        plans.set(key, { file, target: parts.join('/'), size: inspect(file, reviewed, checked, build, runtime) });
    }
    for (const plan of plans.values()) {
        for (let ancestor = path.dirname(plan.file); ancestor !== build; ancestor = path.dirname(ancestor)) {
            if (plans.has(lower(ancestor))) reject(`Overlapping targets: ${plan.target}`);
        }
    }
    const disposable = () => fs.readdirSync(build).filter(name => !persistent.has(lower(name)));
    if (requireClean && disposable().some(name => !plans.has(lower(path.join(build, name))))) {
        reject('Targets do not cover all disposable build children');
    }
    for (const { file, target, size } of plans.values()) {
        if (apply) {
            fs.rmSync(file, { recursive: true });
            if (exists(file)) reject(`Target remains: ${target}`);
        }
        report({ Target: target, Bytes: size.bytes, Files: size.files, Deleted: apply });
    }
    if (requireClean && apply && disposable().length) reject('Disposable build content remains after cleanup');
}

module.exports = clearBuild;
module.exports.acceptanceChain = acceptanceChain;
module.exports.archivePlan = archivePlan;
module.exports.expireArchive = expireArchive;
if (require.main === module) {
    try {
        clearBuild(process.argv.slice(2));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
