'use strict';

const fs = require('node:fs');
const path = require('node:path');
const repo = path.resolve(__dirname, '../..');
const cache = path.join(repo, 'build');
const ini = path.join(repo, 'temp.ini');

function parse(text) {
    const match = /^\[temp\]\r?\nPath=([^\r\n]+)\r?\nMaxMB=([1-9]\d*)\r?\n?$/.exec(text);
    if (!match || !(process.platform === 'win32'
        ? /^Z:[\\/]nxvm$/i.test(match[1])
        : path.isAbsolute(match[1]) && path.normalize(match[1]) === match[1] &&
          path.basename(match[1]) === 'nxvm' && match[1] !== repo))
        throw Error('Expected temp.ini [temp], dedicated absolute nxvm path and positive MaxMB');
    return { root: path.normalize(match[1]), limit: BigInt(match[2]) * 1048576n };
}

function directory(dir) {
    if (!fs.lstatSync(dir).isDirectory() || path.relative(dir, fs.realpathSync.native(dir)))
        throw Error('Redirected workspace: ' + dir);
}

function checkCache(dir) {
    if (!fs.existsSync(dir)) return;
    directory(dir);
    for (const name of fs.readdirSync(dir)) {
        if (!['.ccache', '.ninja'].includes(name)) throw Error('Non-cache build entry: ' + name);
        directory(path.join(dir, name));
    }
}

let counter;
function usage(dir) {
    // Node Dirent lacks sizes. Win32 returns them in the directory listing.
    if (process.platform === 'win32' && dir !== process.env.NXVM_TEST_OUTPUT) {
        const { execFileSync, spawnSync } = require('node:child_process');
        counter ??= execFileSync(require('./cmake.js').cmake,
            ['-DWORKSPACE_USAGE=ON', '-P', path.join(__dirname, 'desktop.cmake')],
            { encoding: 'utf8', windowsHide: true, timeout: 60000 }).trim();
        const result = spawnSync(counter, [dir], { encoding: 'utf8', windowsHide: true });
        if (result.status === 2) throw Error('Linked workspace entry: ' + dir);
        if (result.status !== 0 || !/^\d+\s*$/.test(result.stdout))
            throw result.error || Error('Incomplete workspace scan: ' + dir);
        return BigInt(result.stdout);
    }
    return walk(dir);
}

function walk(dir) {
    let bytes = 0n;
    for (const name of fs.readdirSync(dir)) {
        const file = path.join(dir, name);
        const info = fs.lstatSync(file, { throwIfNoEntry: false });
        if (!info) continue;
        if (info.isSymbolicLink()) throw Error('Linked workspace entry: ' + file);
        bytes += info.isDirectory() ? walk(file) : BigInt(info.size);
    }
    return bytes;
}

if (!fs.lstatSync(ini).isFile()) throw Error('Expected a regular temp.ini');
const { root, limit } = parse(fs.readFileSync(ini, 'utf8'));
const archive = path.join(root, 'archive');
const current = path.join(root, 'current');

function check(scope = root) {
    checkCache(cache);
    directory(scope);
    const bytes = usage(scope);
    if (bytes > limit) throw Error('temp.ini quota exceeded: ' + bytes + ' > ' + limit);
    return bytes;
}

function prepare() {
    for (const dir of [root, archive, current]) {
        if (!fs.existsSync(dir)) fs.mkdirSync(dir, { recursive: true });
        directory(dir);
    }
    for (const key of ['TMP', 'TEMP', 'TMPDIR']) process.env[key] = current;
}


function evidence(file) {
    const relative = path.relative(root, file);
    if (!/^run-[a-f0-9-]{36}(?:[\\/]|$)/.test(relative) || fs.existsSync(file)) return file;
    return path.join(archive, relative);
}

// Close only named, settled evidence chains. Do not infer ownership from age.
function retain(id) {
    if (!/^run-[a-f0-9-]{36}$/.test(id)) throw Error('Expected run ID: ' + id);
    const dir = path.join(root, id);
    directory(dir);
    const receipt = JSON.parse(fs.readFileSync(path.join(dir, 'receipt.json')));
    if (![0, 1].includes(receipt.rc)) throw Error('Incomplete receipt: ' + id);
    const release = path.join(dir, 'release');
    if (fs.existsSync(release) && !['complete', 'rolled-back'].some(
        name => fs.existsSync(path.join(release, name)))) throw Error('Recover publication first: ' + id);
    const destination = path.join(archive, id);
    if (fs.existsSync(destination)) throw Error('Existing archive: ' + id);
    fs.renameSync(dir, destination);
}

function spent(file) {
    const name = path.relative(current, file).replaceAll('\\', '/');
    if (/^[\w.-]+\/[\w.-]+\/(slot-\d+)\/\1\.ctest\/CTestTestfile\.cmake$/.test(name))
        return /^subdirs\(\[\[.+\]\]\)\n$/.test(fs.readFileSync(file, 'utf8'));
    if (!/^(products|packages)\/x(64|86)\/[\w-]+\/[\w.-]+\.(exe|dll|ini)(\.sha256)?$/.test(name))
        return false;
    const output = file.replace(/\.sha256$/, '');
    return require('./publication.js').hash(output) === fs.readFileSync(output + '.sha256', 'utf8');
}

// Inspect graph scratch files after their producers exit. Only
// the reviewed set of paths and bytes can be removed at S completion.
function graphs(review, dir = path.join(current, 'graphs')) {
    const entries = [];
    function collect(folder) {
        if (!fs.lstatSync(folder).isDirectory()) throw Error('Unsafe graph root: ' + folder);
        for (const name of fs.readdirSync(folder).sort()) {
            const file = path.join(folder, name);
            const item = fs.lstatSync(file);
            if (name === '.git' || item.isSymbolicLink()) throw Error('Unsafe graph input: ' + file);
            if (item.isDirectory()) collect(file);
            else {
                if (!item.isFile() || item.nlink !== 1) throw Error('Unsafe graph file: ' + file);
                entries.push([path.relative(dir, file), require('./publication.js').hash(file)]);
            }
        }
    }
    collect(dir);
    const digest = require('node:crypto').createHash('sha256').update(JSON.stringify(entries)).digest('hex');
    if (review === undefined) return { digest, entries };
    if (digest !== review) throw Error('Graph files changed since review');
    return new Set(entries.map(([name]) => path.join(dir, name)));
}

function validateRoot() {
    directory(root);
    usage(root);
}

function finish(ids) {
    const reviewed = ids[0]?.startsWith('--graphs=') ? graphs(ids.shift().slice(9)) : new Set();
    const files = fs.readdirSync(current, { recursive: true }).map(name => path.join(current, name));
    const dirs = [];
    const outputs = [];
    for (const file of files) {
        if (fs.lstatSync(file).isDirectory()) dirs.push(file);
        else if (reviewed.has(file) || spent(file)) outputs.push(file);
        else throw Error('Live or unowned temporary output: ' + file);
    }
    for (const id of ids) retain(id);
    for (const file of outputs) fs.unlinkSync(file);
    for (const dir of dirs.sort((a, b) => b.length - a.length)) fs.rmdirSync(dir);
    for (const width of ['x64','x86']) {
        const file = path.join(root, '.windows-' + width + '.lock');
        if (fs.existsSync(file) && fs.statSync(file).size === 0) fs.unlinkSync(file);
    }
    console.log('Removed files', outputs.length);
}

function reportRemaining() {
    const remaining = fs.readdirSync(root).filter(name => !['archive', 'current', '.qualification-lock'].includes(name));
    if (remaining.length) throw Error('Unresolved workspace entries: ' + remaining.join(', '));
    console.log('Retained bytes', check());
}

function lease(pid, dir) {
    return dir ? pid + ' ' + path.basename(dir) : String(pid);
}

if (require.main === module) {
    prepare();
    // The coordinator checks the entire quota before and after qualification.
    // Nested CMake must not traverse live fixtures in unrelated test slots.
    const slot = process.env.NXVM_TEST_OUTPUT;
    if (slot) {
        const owner = JSON.parse(fs.readFileSync(path.join(root, '.qualification-lock', 'owner.json')));
        const parts = path.relative(current, slot).split(path.sep);
        if (parts.length !== 3 || parts.includes('..') || !/^slot-\d+$/.test(parts[2]) ||
            fs.readFileSync(path.join(slot, '.lease'), 'utf8') !== lease(owner.pid, owner.dir))
            throw Error('Unowned test output: ' + slot);
    }
    // The coordinator checks the entire workspace on entry and exit.
    // Its build children share that check only while the same run owns
    // the lock. Standalone commands still account for the entire root.
    const run = process.env.NXVM_QUALIFICATION_DIR;
    if (!slot && run) {
        const owner = JSON.parse(fs.readFileSync(path.join(root, '.qualification-lock', 'owner.json')));
        if (owner.dir !== run || path.dirname(run) !== root) throw Error('Unowned qualification directory');
        process.kill(owner.pid, 0);
        checkCache(cache);
        directory(current);
    } else check(slot);
    console.log(root.replaceAll('\\', '/'));
}

module.exports = { lease, parse, root, archive, current, checkCache, check, prepare, evidence, graphs, finish, reportRemaining, validateRoot };
