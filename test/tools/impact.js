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
for (const dir of ['src/app-runos', 'test/app-runos', 'cmake/runos', 'tools/runos']) {
    const paths = [dir + '/probe'];
    assert.deepEqual(receivers(paths, products, true, true), {
        product: 'runos', layers: ['runos'], outputs: [products[0]]
    });
    assert.deepEqual(receivers(paths, products, false, true).outputs, products);
    assert.deepEqual(receivers(paths, products, true, false).outputs, products);
}
// Private backend edits, mixed roots, common ABI and missing baseline.
const pc = ['nxvm', 'myob300', 'mypc110'];
const native = [...pc.map(k => 'assets/' + k + 'whp.dll'), products[0]];
const soft = [...pc, 'my5160', 'my5170', 'myraidenii'].flatMap(k =>
    ['32', '64'].map(a => 'assets/' + k + a + '.dll'));
const roster = [...native, ...soft, 'assets/mynes64.dll', 'assets/mynes32.dll', 'assets/nxvm64.exe', 'assets/nxvm32.exe'];
assert.deepEqual(receiverFiles(), [...roster].sort());
const whp = ['src/x86-core-whp/executor.c', 'test/x86-core-whp/integration/machine_smoke.c'];
const selected = paths => receivers(paths, roster, true, true).outputs;
assert.deepEqual(selected(['src/app-host/main.c']), roster);
assert.deepEqual(selected(['src/app-mynes/product/main.c']), ['assets/mynes64.dll', 'assets/mynes32.dll']);
assert.deepEqual(selected(whp), native);
assert.deepEqual(receivers([], roster, false, false, 'x86-core-whp').outputs, native);
assert.deepEqual(selected(['src/x86-core-soft/core.c']), soft);
assert.deepEqual(selected([...whp, 'src/app-mypc110/main.c']), [...native, ...soft.filter(f => f.includes('mypc110'))]);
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
    for (const dir of ['src/app-runos', 'src/lib', 'tools/nxvm', 'assets/runos', 'assets/other'])
        fs.mkdirSync(dir, { recursive: true });
    const write = (f, data) => fs.writeFileSync(f, data);
    write('src/lib/common.c', 'original');
    write('src/app-runos/main.c', 'preview');
    write('assets/runoswhp.dll', 'runos');
    write('assets/nxvm64.exe', 'other');
    git('add', '--', 'src/lib/common.c', 'src/app-runos/main.c', 'assets/runoswhp.dll', 'assets/nxvm64.exe');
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
    assert.equal(selectBase().baseline, base);
    const { jointLarge } = require('../../tools/shared/baseline.js');
    const packet = 'docs/nxvm/states/CURRENT.md';
    const grant = '### M1 T2 S3 Example\n| Verification | Owner-approved unrestricted Windows Large. Scope |';
    assert(!jointLarge());
    fs.mkdirSync(path.dirname(packet), { recursive: true });
    write(packet, '## Active packet\nNo active task.\n## Earlier\n' + grant);
    assert(!jointLarge());
    write(packet, '## Active packet\n' + grant);
    assert(jointLarge());
    fs.unlinkSync(packet);
    const closed = '## Active packet\r\n\r\nNo active RunOS task. T41 closed.\r\n';
    write('docs/runos/states/CURRENT.md', closed + '\r\n## Earlier deliveries\r\n### M2 T41 S9');
    assert(!selectBase().reliable);
    write('docs/runos/states/CURRENT.md', closed + '\r\n### M2 T42 S1');
    assert.equal(selectBase().baseline, base);
    write('docs/runos/states/CURRENT.md', '## Status\n');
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
    write('src/app-runos/probe.c', 'new');
    assert.throws(() => impact(undefined, true, undefined, 'nxvm'), /Cannot isolate/);
    const scoped = impact(undefined, true);
    assert.deepEqual(scoped.outputs, ['assets/runoswhp.dll']);
    assert.deepEqual(scoped.changed, ['src/app-runos/probe.c']);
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
    assert.deepEqual(impact(undefined, true).pending, [target]);
    assert.deepEqual(pendingOutputs(base, []), []);
    write(target, 'external');
    assert.equal(impact(undefined, true).product, 'all');
    write(target, 'staged');
    fs.appendFileSync(journal, ' ');
    assert.deepEqual(pendingOutputs(base, [target]), []);
    write(target, 'runos');
    write('assets/nxvm64.exe', 'changed');
    assert.throws(() => protect(scoped), /Unrelated/);
    write('assets/nxvm64.exe', 'other');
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
