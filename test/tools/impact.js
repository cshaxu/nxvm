'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { git, head } = require('../../tools/shared/handoff.js');
const { impact, protect, preflight, receivers } = require('../../tools/shared/impact.js');
// Path policy has no Git dependency. Exercise it independently of
// the real index, ancestry and worktree transitions below.
const products = ['assets/runos/runos.exe', 'assets/other/app.exe'];
assert.deepEqual(receivers([], products, true, true).outputs, products);
for (const dir of ['src/app-runos', 'test/app-runos', 'cmake/runos', 'tools/runos']) {
    const paths = [dir + '/probe'];
    assert.deepEqual(receivers(paths, products, true, true), {
        product: 'runos', layers: ['runos'], outputs: [products[0]]
    });
    assert.deepEqual(receivers(paths, products, false, true).outputs, products);
    assert.deepEqual(receivers(paths, products, true, false).outputs, products);
}
const root = fs.mkdtempSync(path.resolve(__dirname, '../../build/impact-'));
const previous = process.cwd();
try {
    process.chdir(root);
    git('init', '-b', 'fixture');
    fs.appendFileSync('.git/config', [
        '', '[user]', 'name = Local fixture', 'email = fixture@example.invalid',
        '[commit]', 'gpgsign = false', '[core]', 'hooksPath = no-hooks',
        '[remote "origin"]', 'url = .', ''
    ].join('\n'));
    for (const dir of ['src/app-runos', 'src/lib', 'tools/nxvm', 'assets/runos', 'assets/other'])
        fs.mkdirSync(dir, { recursive: true });
    const write = (f, data) => fs.writeFileSync(f, data);
    write('src/lib/common.c', 'original');
    write('src/app-runos/main.c', 'preview');
    write('assets/runos/runos.exe', 'runos');
    write('assets/other/app.exe', 'other');
    git('add', '--', 'src/lib/common.c', 'src/app-runos/main.c', 'assets/runos/runos.exe', 'assets/other/app.exe');
    const tree = git('rev-parse', git('write-tree') + ':src/lib');
    write('tools/nxvm/shared_baseline.json', JSON.stringify({ trees: { 'src/lib': tree } }));
    git('add', '--', 'tools/nxvm/shared_baseline.json');
    git('commit', '-m', 'fixture');
    const base = head();
    fs.appendFileSync('.git/info/exclude', '\n/build/\n');
    const { selectBase, recordPush } = require('../../tools/shared/baseline.js');
    const proof = path.resolve('build/run-verified/receipt.json');
    fs.mkdirSync(path.dirname(proof), { recursive: true });
    const selection = path.resolve('build/run-verified/selection.json');
    write(selection, '[1]');
    const results = { total: 1, selection: require('../../tools/shared/publication.js').hash(selection) };
    const state = { phase: 'tested', head: base, pushed: base, ref: 'refs/heads/fixture',
        layers: [], acceptance: { depth: 'full', results, test: 'run-verified' } };
    const receipt = { entry: 'delivery', action: 'push', rc: 0, state };
    assert.equal(selectBase().baseline, null);
    write(proof, JSON.stringify(receipt));
    recordPush(proof, { ...receipt, rc: 1 });
    recordPush(proof, { ...receipt, state: { ...state, acceptance: { depth: 'small' } } });
    assert(!selectBase().reliable);
    recordPush(proof, receipt);
    assert.equal(selectBase().baseline, base);
    assert.equal(selectBase(undefined, 'new').reliable, false);
    results.verifiers = { key: 'exact', tasks: {} };
    write(proof, JSON.stringify(receipt));
    recordPush(proof, receipt);
    assert.deepEqual(selectBase(undefined, 'exact'), results.verifiers);
    assert.equal(selectBase(undefined, 'changed').reliable, false);
    write('src/app-runos/probe.c', 'new');
    const scoped = impact(undefined, true);
    assert.deepEqual(scoped.outputs, ['assets/runos/runos.exe']);
    assert.deepEqual(scoped.changed, ['src/app-runos/probe.c']);
    protect(scoped);
    write('assets/other/app.exe', 'changed');
    assert.throws(() => protect(scoped), /Unrelated/);
    write('assets/other/app.exe', 'other');
    git('add', '--', 'src/app-runos/probe.c');
    git('commit', '-m', 'private');
    write('src/app-runos/main.c', 'second edit');
    const pending = impact(undefined, true);
    assert.deepEqual(pending.changed, ['src/app-runos/main.c', 'src/app-runos/probe.c']);
    assert.equal(pending.baseline, base);
    assert.equal(pending.product, 'runos');
    git('mv', 'src/lib/common.c', 'src/app-runos/common.c');
    const moved = impact(base, true);
    assert(moved.changed.includes('src/lib/common.c') && moved.changed.includes('src/app-runos/common.c'));
    assert.equal(moved.product, 'all');
    fs.appendFileSync(proof, ' ');
    assert.equal(selectBase().reliable, false);
    assert.equal(selectBase(base).baseline, base);
    const file = 'src/lib/check.c';
    write(file, 'fixture');
    const digest = require('../../tools/shared/publication.js').hash(file).toUpperCase();
    write('src/lib/MANIFEST.sha256', '# sha256-manifest-v1\n' + digest + '  check.c\n');
    preflight([file]);
    write(file, 'edited');
    assert.throws(() => preflight([file]), /MANIFEST/);
} finally {
    process.chdir(previous);
    fs.rmSync(root, { recursive: true });
}
