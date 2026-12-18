'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { git, head, branch, inputs, handoff } = require('../../tools/shared/handoff.js');
const cwd = process.cwd();
const root = fs.mkdtempSync(path.resolve(__dirname, '../../build/handoff-'));
try {
    process.chdir(root);
    git('init', '--bare', 'remote');
    git('init', '-b', 'local', 'work');
    process.chdir('work');
    git('config', 'user.name', 'Local fixture');
    git('config', 'user.email', 'fixture@example.invalid');
    git('config', 'commit.gpgsign', 'false');
    git('config', 'core.hooksPath', 'no-hooks');
    git('remote', 'add', 'origin', '../remote');
    fs.writeFileSync('old', 'data');
    git('add', '--', 'old');
    git('commit', '-m', 'baseline');
    git('push', 'origin', 'local');
    git('mv', 'old', 'new');
    let state = { head: head(), ref: branch(), inputs: inputs([]), outputs: [], rows: [] };
    const act = (action, ...args) => handoff(state, action, args);
    assert.throws(() => act('review', 'new'), /paths/);
    assert.throws(() => act('commit', git('write-tree'), 'bad'), /Review/);
    state = act('review', 'new', 'old');
    const tree = state.review.tree;
    assert.throws(() => act('commit', 'wrong', 'bad'), /Review/);
    fs.writeFileSync('new', 'changed');
    assert.throws(() => act('commit', tree, 'bad'), /inputs/);
    fs.writeFileSync('new', 'data');
    state = act('commit', tree, 'rename fixture');
    assert.throws(() => act('push', state.head.slice(0, 7)), /baseline/);
    state = act('push', state.head);
    assert.equal(state.pushed, head());
} finally {
    process.chdir(cwd);
    fs.rmSync(root, { recursive: true });
}
