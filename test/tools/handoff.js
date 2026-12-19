'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { git, head, branch, inputs, handoff } = require('../../tools/shared/handoff.js');
const cwd = process.cwd();
const root = fs.mkdtempSync(path.resolve(__dirname, '../../build/handoff-'));
async function exercise() {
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
    let state = { head: head(), ref: branch(), inputs: await inputs([]), outputs: [], rows: [] };
    const expected = require('node:crypto').createHash('sha256').update(['new', '4', 'data'].join('\0'));
    assert.equal(state.inputs, expected.digest('hex'));
    fs.writeFileSync('other', '');
    assert.notEqual(await inputs([]), state.inputs);
    assert.equal(await inputs(['other']), state.inputs);
    fs.unlinkSync('other');
    const act = (action, ...args) => handoff(state, action, args);
    await assert.rejects(() => act('review', 'new'), /paths/);
    await assert.rejects(() => act('commit', git('write-tree'), 'bad'), /Review/);
    state = await act('review', 'new', 'old');
    const tree = state.review.tree;
    await assert.rejects(() => act('commit', 'wrong', 'bad'), /Review/);
    fs.writeFileSync('new', 'edit');
    await assert.rejects(() => act('commit', tree, 'bad'), /inputs/);
    fs.writeFileSync('new', 'data');
    state = await act('commit', tree, 'rename fixture');
    await assert.rejects(() => act('push', state.head.slice(0, 7)), /baseline/);
    state = await act('push', state.head);
    assert.equal(state.pushed, head());
    const { testInputs } = require('../../tools/shared/handoff.js');
    fs.mkdirSync('test/tools', { recursive: true });
    const leaf = 'test/tools/owners.js';
    fs.writeFileSync(leaf, 'first');
    const before = {}, after = {}, product = {};
    const first = await inputs([], before);
    fs.writeFileSync(leaf, 'second');
    assert.notEqual(await inputs([], after), first);
    assert.equal(before.fixed, after.fixed);
    assert.notDeepEqual(testInputs({ group: 'checks', expected: ['repository.owners'] }, before.leaves),
        testInputs({ group: 'checks', expected: ['repository.owners'] }, after.leaves));
    assert.deepEqual(testInputs({ group: 'integration' }, after.leaves), {});
    const unit = { owner: 'x86-core-soft', group: 'unit' };
    const manifest = { 'test/x86-core-soft/MANIFEST.sha256': 'changed' };
    assert.deepEqual(testInputs(unit, manifest), manifest);
    assert.deepEqual(testInputs({ ...unit, owner: 'lib' }, manifest), {});
    fs.writeFileSync('new', 'different product');
    await inputs([], product);
    assert.notEqual(after.fixed, product.fixed);

    const original = {}, changed = {};
    fs.writeFileSync('test/verify_diagnostic.cmake', 'original');
    await inputs([], original);
    fs.writeFileSync('test/verify_diagnostic.cmake', 'modified');
    await inputs([], changed);
    assert.notEqual(original.probes, changed.probes);
    assert.notEqual(original.fixed, changed.fixed);
}

exercise().finally(() => {
    process.chdir(cwd);
    fs.rmSync(root, { recursive: true });
});
