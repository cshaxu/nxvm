'use strict';

const fs = require('node:fs');
const path = require('node:path');
const build = path.resolve(__dirname, '../../build');
const current = path.join(build, 'current');
const active = new Set();

function directory(parent, name) {
    if (!/^[a-z0-9][a-z0-9._-]*$/i.test(name)) throw Error('Invalid workspace component: ' + name);
    if (!fs.lstatSync(parent).isDirectory()) throw Error('Linked output parent: ' + parent);
    const dir = path.join(parent, name);
    fs.mkdirSync(dir, { recursive: true });
    if (!fs.lstatSync(dir).isDirectory()) throw Error('Unsafe workspace: ' + dir);
    return dir;
}

// The supervisor has closed before this record is issued. Only known
// CTest outputs are eligible for replay after interruption.
const outputs = new Set(['LastTest.log', 'LastTestsFailed.log', 'CTestCostData.txt',
    'LastTestsDisabled.log', 'LastTest.log.tmp', 'CTestCostData.txt.tmp']);

function inspectSlot(root, clear) {
    if (!fs.lstatSync(root).isDirectory()) throw Error('Replaced workspace: ' + root);
    const test = path.basename(root) + '.ctest';
    for (const name of fs.readdirSync(root)) {
        const item = path.join(root, name);
        if (name === '.lease' || name === '.closed') continue;
        if (!fs.lstatSync(item).isDirectory()) throw Error('Unowned output: ' + item);
        if (name !== test) {
            if (fs.readdirSync(item).length) throw Error('Residual output: ' + item);
            continue;
        }
        for (const file of fs.readdirSync(item, { recursive: true })) {
            const target = path.join(item, file);
            const st = fs.lstatSync(target);
            if (st.isDirectory() && ['Testing', path.join('Testing', 'Temporary')].includes(file)) continue;
            if (!st.isFile() || st.nlink !== 1) throw Error('Unsafe CTest output: ' + target);
            if (file === 'CTestTestfile.cmake') continue;
            if (!clear || path.dirname(file) !== path.join('Testing', 'Temporary') ||
                !outputs.has(path.basename(file))) throw Error('Unmanaged CTest output: ' + target);
            fs.unlinkSync(target);
        }
    }
}

function reap(root) {
    const lock = path.join(root, '.lease');
    const closed = path.join(root, '.closed');
    if (!fs.existsSync(closed)) return;
    const pid = Number(fs.readFileSync(closed, 'utf8'));
    if (!Number.isSafeInteger(pid) || pid < 1) throw Error('Invalid lease: ' + root);
    try { process.kill(pid, 0); throw Error('Active workspace: ' + root); }
    catch (e) { if (e.code !== 'ESRCH') throw e; }
    if (fs.readFileSync(lock, 'utf8') !== String(pid)) throw Error('Lost lease: ' + root);
    inspectSlot(root, true);
    fs.unlinkSync(closed);
    fs.unlinkSync(lock);
}

function verifySlot(root) {
    const parts = path.relative(current, root).split(path.sep);
    if (parts.length !== 3 || !/^slot-\d+$/.test(parts[2]) || parts.includes('..'))
        throw Error('Invalid slot: ' + root);
    if (!fs.lstatSync(current).isDirectory()) throw Error('Unsafe current root');
    let p = current;
    for (const part of parts) {
        p = path.join(p, part);
        if (!fs.lstatSync(p).isDirectory()) throw Error('Unsafe slot: ' + p);
    }
    if (['.lease', '.closed'].some(file => fs.existsSync(path.join(root, file))))
        throw Error('Active or interrupted workspace: ' + root);
    inspectSlot(root, false);
}

// A fixed root survives its users. Claim it before checking old contents.
// Missing proof of child exit must never authorize removal of another job.
function acquire(owner, graph, slot) {
    if (!Number.isSafeInteger(slot) || slot < 0) throw Error('Invalid slot');
    const base = directory(directory(directory(build, 'current'), owner), graph);
    const root = directory(base, 'slot-' + slot);
    const lock = path.join(root, '.lease');
    reap(root);
    fs.writeFileSync(lock, String(process.pid), { flag: 'wx' });
    try {
        inspectSlot(root, false);
        active.add(root);
        return root;
    } catch (error) {
        fs.unlinkSync(lock);
        throw error;
    }
}

function release(root) {
    if (!active.has(root)) throw Error('Unowned workspace: ' + root);
    const lock = path.join(root, '.lease');
    if (fs.readFileSync(lock, 'utf8') !== String(process.pid)) throw Error('Lost lease: ' + root);
    fs.unlinkSync(lock);
    active.delete(root);
}

function verify() {
    if (active.size) throw Error('Unreleased workspaces: ' + [...active].join(', '));
}

function fixture(name) {
    let parent = process.env.NXVM_TEST_OUTPUT;
    if (parent) {
        const parts = path.relative(current, path.resolve(parent)).split(path.sep);
        if (parts.length !== 3 || !/^slot-[0-9]+$/.test(parts[2]) ||
            !fs.existsSync(path.join(parent, '.lease'))) throw Error('Invalid test output: ' + parent);
        parent = parts.reduce(directory, directory(build, 'current'));
    } else {
        parent = directory(directory(build, 'current'), 'standalone');
    }
    const dir = directory(parent, name);
    const claim = path.join(parent, name + '.busy');
    fs.writeFileSync(claim, String(process.pid), { flag: 'wx' });
    if (fs.readdirSync(dir).length) {
        fs.unlinkSync(claim);
        throw Error('Unknown fixture contents: ' + dir);
    }
    const cwd = process.cwd();
    process.once('exit', () => {
        if (process.cwd() === dir) process.chdir(cwd);
        if (fs.existsSync(dir)) {
            if (!fs.lstatSync(dir).isDirectory()) throw Error('Replaced fixture: ' + dir);
            for (const file of fs.readdirSync(dir))
                fs.rmSync(path.join(dir, file), { recursive: true, maxRetries: 2, retryDelay: 30 });
        }
        if (fs.readFileSync(claim, 'utf8') !== String(process.pid)) throw Error('Lost fixture: ' + dir);
        fs.unlinkSync(claim);
    });
    return dir;
}

async function batch(dir, request, run) {
    const root = acquire(request.owner, request.id, request.slot);
    const closed = path.join(root, '.closed');
    let failure;
    try {
        await run(root);
    } catch (error) {
        failure = error;
    }
    const start = performance.now();
    try {
        fs.writeFileSync(closed, String(process.pid), { flag: 'wx' });
        inspectSlot(root, true);
        fs.unlinkSync(closed);
        release(root);
        verifySlot(root);
        fs.appendFileSync(path.join(dir, 'scratch.jsonl'), JSON.stringify({
            task: request.task, root: path.relative(build, root), ms: performance.now() - start
        }) + '\n');
    } catch (error) {
        if (failure) throw new AggregateError([failure, error], failure.message + '; ' + error.message);
        throw error;
    }
    if (failure) throw failure;
}

module.exports = { acquire, release, verify, verifySlot, fixture, batch };
