'use strict';

const fs = require('node:fs');
const path = require('node:path');
const { root: build, current, lease } = require('./temp.js');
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

function requireExited(pid, root) {
    if (!Number.isSafeInteger(pid) || pid < 1) throw Error('Invalid lease: ' + root);
    try { process.kill(pid, 0); throw Error('Active workspace: ' + root); }
    catch (e) { if (e.code !== 'ESRCH') throw e; }
}

function claim() {
    return lease(process.pid, process.env.NXVM_QUALIFICATION_DIR);
}

// Only the coordinator holding the global lock may quarantine a named
// run, after explicit confirmation that its entire worker tree exited.
// Keep every file, including unrecognized output and incomplete CTest data.
function recover(dir) {
    const id = path.basename(dir);
    const owner = JSON.parse(fs.readFileSync(path.join(dir, 'coordinator.json')));
    if (owner.id !== id || !/^run-[a-f0-9-]{36}$/.test(id)) throw Error('Invalid coordinator');
    requireExited(owner.pid, dir);
    requireExited(owner.launcher, dir);
    const token = lease(owner.pid, dir);
    const currentRoot = path.join(path.dirname(dir), 'current');
    const slots = [];
    const directories = parent => fs.readdirSync(parent, { withFileTypes: true })
        .filter(entry => entry.isDirectory()).map(entry => entry.name);
    for (const name of directories(currentRoot)) {
        const parent = path.join(currentRoot, name);
        for (const graph of directories(parent)) {
            const base = path.join(parent, graph);
            for (const slot of directories(base).filter(s => /^slot-\d+$/.test(s))) {
                const root = path.join(base, slot);
                const lock = path.join(root, '.lease');
                if (!fs.existsSync(lock) || fs.readFileSync(lock, 'utf8') !== token) continue;
                for (const file of fs.readdirSync(root)) {
                    if (file.endsWith('.busy')) requireExited(Number(fs.readFileSync(path.join(root, file))), root);
                    if (file === '.closed' && fs.readFileSync(path.join(root, file), 'utf8') !== token)
                        throw Error('Lost lease: ' + root);
                }
                slots.push({ name, graph, slot, root });
            }
        }
    }
    for (const { name, graph, slot, root } of slots) {
        const target = directory(directory(directory(dir, 'interrupted-slots'), name), graph);
        fs.renameSync(root, path.join(target, slot));
    }
    return slots.map(item => path.relative(currentRoot, item.root));
}

function reap(root) {
    const lock = path.join(root, '.lease');
    const closed = path.join(root, '.closed');
    if (!fs.existsSync(closed)) return;
    const token = fs.readFileSync(closed, 'utf8');
    requireExited(Number(token.split(' ')[0]), root);
    if (fs.readFileSync(lock, 'utf8') !== token) throw Error('Lost lease: ' + root);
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
    try { fs.writeFileSync(lock, claim(), { flag: 'wx' }); }
    catch (error) {
        if (error.code === 'EEXIST') {
            const [pid, id] = fs.readFileSync(lock, 'utf8').split(' ');
            if (/^run-[a-f0-9-]{36}$/.test(id) && pid !== String(process.pid)) {
                requireExited(Number(pid), root);
                throw Error('Confirm worker exit before delivery.cmd recover ' + id + ' --tasks-exited');
            }
        }
        throw error;
    }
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
    if (fs.readFileSync(lock, 'utf8') !== claim()) throw Error('Lost lease: ' + root);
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
        fs.writeFileSync(closed, claim(), { flag: 'wx' });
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

module.exports = { recover, acquire, release, verify, verifySlot, fixture, batch };
