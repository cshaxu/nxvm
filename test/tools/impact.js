'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { git, head } = require('../../tools/shared/handoff.js');
const { impact, protect } = require('../../tools/shared/impact.js');
const root = fs.mkdtempSync(path.resolve(__dirname, '../../build/impact-'));
const previous = process.cwd();
try {
    process.chdir(root);
    git('init', '-b', 'fixture');
    git('config', 'user.name', 'Local fixture');
    git('config', 'user.email', 'fixture@example.invalid');
    git('config', 'commit.gpgsign', 'false');
    git('config', 'core.hooksPath', 'no-hooks');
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
    assert.equal(impact(base, true).product, 'all');
    for (const dir of ['test/app-runos', 'cmake/runos', 'tools/runos']) {
        fs.mkdirSync(dir, { recursive: true });
        const file = dir + '/probe';
        write(file, 'private');
        assert.equal(impact(base, true).product, 'runos');
        fs.unlinkSync(file);
    }
    write('src/app-runos/probe.c', 'new');
    const scoped = impact(base, true);
    assert.deepEqual(scoped.outputs, ['assets/runos/runos.exe']);
    assert.equal(impact(base, false).product, 'all');
    protect(scoped);
    write('assets/other/app.exe', 'changed');
    assert.throws(() => protect(scoped), /Unrelated/);
    write('assets/other/app.exe', 'other');
    git('add', '--', 'src/app-runos/probe.c');
    git('commit', '-m', 'private');
    assert.equal(impact(base, true).product, 'runos');
    git('mv', 'src/lib/common.c', 'src/app-runos/common.c');
    assert.equal(impact(base, true).product, 'all');
} finally {
    process.chdir(previous);
    fs.rmSync(root, { recursive: true });
}
