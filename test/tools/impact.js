'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { git, head } = require('../../tools/shared/handoff.js');
const { impact, protect, preflight, receivers, receiverFiles } = require('../../tools/shared/impact.js');
// Path policy has no Git dependency. Exercise it independently of
// the real index, ancestry and worktree transitions below.
const products = ['assets/runoswhp.dll', 'assets/nxvm64.exe'];
assert.deepEqual(receivers([], products, true, true).outputs, products);
for (const dir of ['src/dll-runos', 'test/dll-runos', 'cmake/runos', 'tools/runos']) {
    const paths = [dir + '/probe'];
    assert.deepEqual(receivers(paths, products, true, true), {
        product: 'runos', layers: ['runos'], outputs: [products[0]]
    });
    assert.deepEqual(receivers(paths, products, false, true).outputs, products);
    assert.deepEqual(receivers(paths, products, true, false).outputs, products);
}
// Private backend edits, mixed roots, common ABI and missing baseline.
const pc = ['default', 'ob300', 'pc110'];
const native = [...pc.map(k => 'assets/' + k + 'whp.dll'), products[0]];
const soft = [...pc, '5160', '5170', 'raidenii'].flatMap(k =>
    (['default', 'raidenii'].includes(k) ? ['32', '64'] : ['64']).map(a => 'assets/' + k + a + '.dll'));
const roster = [...native, ...soft, 'assets/nes64.dll', 'assets/nes32.dll', 'assets/nxvm64.exe', 'assets/nxvm32.exe'];
const selected = paths => receivers(paths, roster, true, true).outputs;
assert.deepEqual(receiverFiles(), [...roster].sort());
assert.deepEqual(selected(['assets/nxvm.ini', 'assets/runos/data', 'src/dll-nes/a.c']),
    selected(['src/dll-nes/a.c']));
assert.deepEqual(selected(['src/dll-5160/CMakeLists.txt']), selected(['src/dll-5160/main.c']));
assert.deepEqual(selected(['test/dll-ob300/integration/desktop_probe.js']),
    selected(['test/dll-ob300/integration/desktop_native.c']));
const whp = ['src/x86-core-whp/executor.c', 'test/x86-core-whp/integration/machine_smoke.c'];
assert.deepEqual(selected(['src/exe-nxvm/main.c']), roster);
assert.deepEqual(selected(['src/dll-nes/product/main.c']), ['assets/nes64.dll', 'assets/nes32.dll']);
assert.deepEqual(selected(whp), native);
assert.deepEqual(receivers([], roster, false, false, 'x86-core-whp').outputs, native);
assert.deepEqual(selected(['src/x86-core-soft/core.c']), soft);
assert.deepEqual(selected([...whp, 'src/dll-pc110/main.c']), [...native, ...soft.filter(f => f.includes('pc110'))]);
assert.deepEqual(selected(['src/x86-core-base/machine.h']), [...native, ...soft]);
assert.deepEqual(receivers(whp, roster, true, false).outputs, roster);

const root = require('../../tools/shared/workspace.js').fixture('impact');
const previous = process.cwd();
try {
    process.chdir(root);
    git('init', '-b', 'fixture');
    fs.appendFileSync('.git/config', [
        '', '[user]', 'name = Local fixture', 'email = fixture@example.invalid',
        '[commit]', 'gpgsign = false', '[core]', 'hooksPath = no-hooks',
        '[remote "origin"]', 'url = .', ''
    ].join('\n'));
    for (const dir of ['src/dll-runos', 'src/lib', 'tools/nxvm', 'assets/runos', 'assets/other'])
        fs.mkdirSync(dir, { recursive: true });
    const write = (f, data) => fs.writeFileSync(f, data);
    write('src/lib/common.c', 'original');
    write('src/dll-runos/main.c', 'preview');
    write('assets/runoswhp.dll', 'runos');
    write('assets/nxvm64.exe', 'other');
    git('add', '--', 'src/lib/common.c', 'src/dll-runos/main.c', 'assets/runoswhp.dll', 'assets/nxvm64.exe');
    const tree = git('rev-parse', git('write-tree') + ':src/lib');
    write('tools/nxvm/shared_baseline.json', JSON.stringify({ trees: { 'src/lib': tree } }));
    git('add', '--', 'tools/nxvm/shared_baseline.json');
    git('commit', '-m', 'fixture');
    const base = head();
    fs.appendFileSync('.git/info/exclude', '\n/build/\n/accepted/\n');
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
    assert.throws(() => impact(undefined, true, undefined, 'runos'), /Cannot isolate/);
    const limited = { ...receipt, state: { ...state, acceptance: { ...state.acceptance, depth: 'runos' } } };
    write(proof, JSON.stringify(limited));
    recordPush(proof, limited);
    assert(!selectBase().reliable);
    fs.mkdirSync('docs/runos/states', { recursive: true });
    write('docs/runos/states/CURRENT.md', '## Active packet\n');
    assert(!selectBase().reliable);
    fs.unlinkSync('docs/runos/states/CURRENT.md');
    write(proof, JSON.stringify(receipt));
    recordPush(proof, receipt);
    assert.equal(selectBase().baseline, base);
    assert.equal(selectBase(undefined, 'new').reliable, false);
    results.verifiers = { key: 'exact', tasks: {} };
    write(proof, JSON.stringify(receipt));
    recordPush(proof, receipt);
    assert.deepEqual(selectBase(undefined, 'exact'), results.verifiers);
    assert.equal(selectBase(undefined, 'changed').reliable, false);
    assert.deepEqual(impact(undefined, true, undefined, 'runos').outputs, [products[0]]);
    assert.throws(() => impact(undefined, true, undefined, 'lib'), /Cannot isolate/);
    write('assets/nxvm.ini', '[common]');
    assert(impact(undefined, true).assetsOnly);
    assert.deepEqual(impact(undefined, true, undefined, 'runos').outputs, [products[0]]);
    fs.mkdirSync('test/dll-runos', { recursive: true });
    write('test/dll-runos/example.c', 'test');
    assert(impact(undefined, true).testOnly);
    fs.unlinkSync('test/dll-runos/example.c');
    fs.unlinkSync('assets/nxvm.ini');
    write('src/dll-runos/probe.c', 'new');
    assert.throws(() => impact(undefined, true, undefined, 'nxvm'), /Cannot isolate/);
    assert.deepEqual(impact(undefined, true, undefined, 'all').outputs, impact(undefined, false).outputs);
    assert.deepEqual(impact(undefined, true, undefined, ['runos', 'host']).layers, ['runos', 'host']);
    assert.throws(() => impact(undefined, true, undefined, ['host', 'mynes']), /Cannot isolate/);
    const scoped = impact(undefined, true);
    assert.deepEqual(scoped.outputs, ['assets/runoswhp.dll']);
    assert.deepEqual(scoped.changed, ['src/dll-runos/probe.c']);
    protect(scoped);
    const { pendingOutputs, recordPublication } = require('../../tools/shared/baseline.js');
    const journal = path.resolve('build/publication.json');
    const target = products[0];
    write(target, 'staged');
    const rows = [{ target, digest: require('../../tools/shared/publication.js').hash(target) }];
    const publication = { ...receipt, action: 'publish', state: { ...state, phase: 'publish',
        rows, baseline: base, baseProof: { reliable: true } } };
    write(journal, JSON.stringify(publication));
    recordPublication(journal, publication);
    const retry = impact(undefined, true);
    assert.deepEqual(retry.pendingOutputs, [target]);
    assert.equal(retry.pending, undefined, 'Receiver evidence cannot block Git review');
    assert.deepEqual(pendingOutputs(base, []), []);
    write(target, 'external');
    assert.throws(() => impact(undefined, true), /Unverified release change/);
    write(target, 'staged');
    fs.appendFileSync(journal, ' ');
    assert.deepEqual(pendingOutputs(base, [target]), []);
    write(target, 'runos');
    fs.utimesSync('assets/nxvm64.exe', 1, 1);
    assert.throws(() => protect(scoped), /Unrelated/);
    write('assets/nxvm64.exe', 'changed');
    assert.throws(() => protect(scoped), /Unrelated/);
    write('assets/nxvm64.exe', 'other');
    git('add', '--', 'src/dll-runos/probe.c');
    git('commit', '-m', 'private');
    write('src/dll-runos/main.c', 'second edit');
    const pending = impact(undefined, true);
    assert.deepEqual(pending.changed, ['src/dll-runos/main.c', 'src/dll-runos/probe.c']);
    assert.equal(pending.baseline, base);
    assert.equal(pending.product, 'runos');
    git('mv', 'src/lib/common.c', 'src/dll-runos/common.c');
    const moved = impact(base, true);
    assert(moved.changed.includes('src/lib/common.c') && moved.changed.includes('src/dll-runos/common.c'));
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
