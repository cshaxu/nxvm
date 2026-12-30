'use strict';

// Git's index is the review surface. Never add files on behalf of a reviewer.
const fs = require('node:fs');
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const { verify } = require('./publication.js');

function git(...args) {
    return execFileSync('git', ['--literal-pathspecs', ...args],
        { windowsHide: true, encoding: 'utf8', maxBuffer: 64 * 1024 * 1024 }).trimEnd();
}
const head = () => git('rev-parse', 'HEAD');
const branch = () => git('symbolic-ref', 'HEAD');
const remote = ref => git('ls-remote', '--exit-code', 'origin', ref).split(/\s/)[0];

async function readInput(file) {
    try {
        return await fs.promises.readFile(file);
    } catch (error) {
        // Git still lists a tracked deletion until the index is updated.
        if (error.code !== 'ENOENT' && error.code !== 'ENOTDIR') throw error;
    }
}

// Only these runtime test inputs have audited consumers. A rename,
// new file, or anything outside this list still changes the build key.
const leaf = /^test\/(?:tools\/(?:(?:owners|coverage|partial|impact|application|handoff|publication)\.js|verify_automation\.cmake)|(?:x86-core-(?:base|soft|whp)|ibmpc-hardware|ibmpc-machine)\/MANIFEST\.sha256)$/;

function testInputs(row, leaves) {
    if (row.owner === 'repository' || row.group === 'checks') {
        const gate = row.expected[0].match(/^repository\.(coverage|impact|handoff|publication|owners|application)$/);
        if (!gate) return leaves;
        const names = ['test/tools/' + gate[1] + '.js'];
        if (gate[1] === 'owners') names.push('test/tools/partial.js');
        return Object.fromEntries(names.map(f => [f, leaves[f]]));
    }
    if (row.group !== 'unit') return {};
    const manifest = 'test/' + row.owner + '/MANIFEST.sha256';
    return leaves[manifest] ? { [manifest]: leaves[manifest] } : {};
}

async function inputs(outputs, binding) {
    const start = performance.now();
    const files = git('ls-files', '--cached', '--others', '--exclude-standard', '-z');
    const skip = new Set(outputs.map(name => name.replaceAll('\\', '/')));
    const names = [...new Set(files.split('\0'))].filter(f => f && !skip.has(f)).sort();
    const digest = createHash('sha256');
    const fixed = binding && createHash('sha256');
    const probes = binding && createHash('sha256');
    if (binding) binding.leaves = {};
    // Bound simultaneous opens. Keep the original byte order across job counts.
    const jobs = Number(process.env.NXVM_JOBS || 4);
    for (let i = 0; i < names.length; i += jobs) {
        const batch = names.slice(i, i + jobs);
        const contents = await Promise.all(batch.map(readInput));
        for (const [index, content] of contents.entries()) {
            if (content === undefined) continue;
            const name = batch[index];
            const prefix = name + '\0' + content.length + '\0';
            digest.update(prefix).update(content);
            if (fixed) {
                // The frozen CMake mutation suites depend only on these
                // sources, registration rules and the qualification harness.
                if (/^((src|test)\/(lib|kvm|emulator|x86-debug|ibmpc-product)\/|test\/[^/]+\.cmake$|tools\/shared\/(owners|coverage|recovery|qualification|handoff|schedule|baseline)\.js$|docs\/rules\/)/.test(name))
                    probes.update(prefix).update(content);
                if (leaf.test(name) || name === 'tools/nxvm/session-readiness-state.tsv')
                    binding.leaves[name] = createHash('sha256').update(content).digest('hex');
                else fixed.update(prefix).update(content);
            }
        }
    }
    console.log('Input scan', names.length, 'paths', ((performance.now() - start) / 1000).toFixed(3), 's');
    if (binding) binding.probes = probes.digest('hex');
    if (fixed) binding.fixed = fixed.digest('hex');
    return digest.digest('hex');
}

function reviewed(files) {
    const actual = git('diff', '--cached', '--name-only', '--no-renames', '-z').split('\0').filter(Boolean);
    if (!files.length || files.length !== actual.length || new Set(files).size !== files.length ||
        files.some(file => !actual.includes(file)))
        throw new Error('Explicit paths must exactly match the staged diff');
    const dirty = new Set(git('diff', '--name-only', '--no-renames', '-z').split('\0'));
    if (files.some(file => dirty.has(file))) throw new Error('Unstaged change to a reviewed path');
    git('diff', '--cached', '--check');
    return git('write-tree');
}

function push(state) {
    const { head: commit, ref } = state;
    git('push', 'origin', commit + ':' + ref);
    if (remote(ref) !== commit) throw new Error('Remote verification failed');
    return { ...state, pending: null, pushed: commit };
}

async function handoff(state, action, args, saveCommit) {
    const { head: parent, ref, rows, outputs, review, pending } = state;
    if (head() !== parent || branch() !== ref || await inputs(outputs) !== state.inputs)
        throw new Error('Checkout or inputs changed');
    verify(rows, !state.testOnly);
    if (action === 'push') {
        if (args.length !== 1 || args[0] !== parent || !pending || remote(ref) !== pending)
            throw new Error('Unexpected commit or remote baseline');
        return push(state);
    }
    if (pending) throw new Error('Push the preceding owner first');
    if (action === 'review') {
        // A large rename exceeds CMD's argument limit. Bind the caller's
        // independently selected, NUL-delimited list to the exact index.
        if (args.length === 1 && args[0].startsWith('--paths-sha256=')) {
            const paths = git('diff', '--cached', '--name-only', '--no-renames', '-z');
            if (args[0] !== '--paths-sha256=' + createHash('sha256').update(paths).digest('hex'))
                throw new Error('Explicit paths digest mismatch');
            args = paths.split('\0').filter(Boolean);
        }
        const tree = reviewed(args);
        console.log(git('diff', '--cached', '--no-ext-diff', '--no-textconv', '--stat', '-p'));
        console.log('Reviewed tree', tree);
        return { ...state, review: { tree, files: args } };
    }
    const [tree, message] = args;
    if (!['commit', 'commit-push'].includes(action) || args.length !== 2 || !message.trim() || !review ||
        tree !== review.tree || reviewed(review.files) !== tree || remote(ref) !== parent)
        throw new Error('Review, commit message or baseline mismatch');
    // Verify the exact proposed release, including unchanged receivers on a private update.
    if (review.files.some(file => /^assets\/[^/]+\.(exe|dll)$/i.test(file))) {
        const { receiverFiles } = require('./impact.js');
        const { abi } = require('./publication.js');
        for (const file of receiverFiles()) {
            const image = execFileSync('git', ['cat-file', 'blob', ':' + file],
                { windowsHide: true, maxBuffer: 64 * 1024 * 1024 });
            if (!image.includes(abi + '\0')) throw Error('Mixed ABI in staged release: ' + file);
        }
    }
    git('commit', '-m', message);
    const commit = head();
    if (git('rev-parse', 'HEAD^{tree}') !== tree || git('rev-list', '--parents', '-1', 'HEAD') !== commit + ' ' + parent)
        throw new Error('Unexpected committed tree or parent');
    console.log('Verified commit', commit);
    const committed = { ...state, review: null, pending: parent, head: commit };
    if (action === 'commit') return committed;
    // Same reviewed tree, same process and same qualification lock. The
    // baseline was checked immediately before commit. No force push.
    saveCommit(committed);
    return push(committed);
}

module.exports = { git, head, branch, inputs, handoff, testInputs };
