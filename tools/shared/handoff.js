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

function inputs(outputs) {
    const files = git('ls-files', '--cached', '--others', '--exclude-standard', '-z');
    const digest = createHash('sha256');
    const skip = new Set(outputs.map(name => name.replaceAll('\\', '/')));
    for (const file of [...new Set(files.split('\0').filter(Boolean))].sort()) {
        if (skip.has(file) || !fs.existsSync(file)) continue;
        const content = fs.readFileSync(file);
        digest.update(file + '\0' + content.length + '\0').update(content);
    }
    return digest.digest('hex');
}

function reviewed(files) {
    const actual = git('diff', '--cached', '--name-only', '--no-renames', '-z').split('\0').filter(Boolean);
    if (!files.length || files.length !== actual.length || new Set(files).size !== files.length ||
        files.some(file => !actual.includes(file)))
        throw new Error('Explicit paths must exactly match the staged diff');
    git('diff', '--exit-code', '--quiet', '--', ...files);
    git('diff', '--cached', '--check');
    return git('write-tree');
}

function handoff(state, action, args) {
    const { head: parent, ref, rows, outputs, review, pending } = state;
    if (head() !== parent || branch() !== ref || inputs(outputs) !== state.inputs)
        throw new Error('Checkout or inputs changed');
    verify(rows, true);
    if (action === 'push') {
        if (args.length !== 1 || args[0] !== parent || !pending || remote(ref) !== pending)
            throw new Error('Unexpected commit or remote baseline');
        git('push', 'origin', parent + ':' + ref);
        if (remote(ref) !== parent) throw new Error('Remote verification failed');
        return { ...state, pending: null, pushed: parent };
    }
    if (pending) throw new Error('Push the preceding owner first');
    if (action === 'review') {
        const tree = reviewed(args);
        console.log(git('diff', '--cached', '--no-ext-diff', '--no-textconv', '--stat', '-p'));
        console.log('Reviewed tree', tree);
        return { ...state, review: { tree, files: args } };
    }
    const [tree, message] = args;
    if (action !== 'commit' || args.length !== 2 || !message.trim() || !review ||
        tree !== review.tree || reviewed(review.files) !== tree || remote(ref) !== parent)
        throw new Error('Review, commit message or baseline mismatch');
    git('commit', '-m', message);
    const commit = head();
    if (git('rev-parse', 'HEAD^{tree}') !== tree || git('rev-list', '--parents', '-1', 'HEAD') !== commit + ' ' + parent)
        throw new Error('Unexpected committed tree or parent');
    console.log('Verified commit', commit);
    return { ...state, review: null, pending: parent, head: commit };
}

module.exports = { git, head, branch, inputs, handoff };
