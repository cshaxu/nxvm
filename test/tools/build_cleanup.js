'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const clearBuild = require('../../tools/shared/clear_build.js');
const repository = path.resolve(__dirname, '../..');
const temp = require('../../tools/shared/temp.js');
const scratch = path.join(temp.root, 'cleanup-contract');
fs.mkdirSync(scratch);
const build = scratch;
const name = path.basename(scratch);
const ordinary = path.join(scratch, 'ordinary.txt');
const media = path.join(scratch, 'fixture.img');
const git = path.join(scratch, '.git');
const link = path.join(scratch, 'junction');

function run(args, expected) {
    const results = [];
    const execute = () => clearBuild(args, row => results.push(row), build);
    if (expected) assert.throws(execute, new RegExp(expected));
    else execute();
    return results;
}

try {
    const { recover } = require('../../tools/shared/workspace.js');
    const stopped = require('node:child_process').spawnSync(process.execPath, ['-e', ''], { windowsHide: true });
    assert.equal(stopped.status, 0);
    const pid = stopped.pid;
    const id = 'run-' + crypto.randomUUID();
    const dir = path.join(scratch, id);
    fs.mkdirSync(dir);
    const owner = launcher => fs.writeFileSync(path.join(dir, 'coordinator.json'), JSON.stringify({ id, pid, launcher }));
    const slot = path.join('repository', 'x64', 'slot-0');
    const leased = path.join(scratch, 'current', slot);
    const other = path.join(leased, '..', 'slot-1');
    fs.mkdirSync(leased, { recursive: true });
    fs.mkdirSync(other);
    fs.writeFileSync(path.join(leased, '.lease'), temp.lease(pid, dir));
    fs.writeFileSync(path.join(other, '.lease'), temp.lease(pid, 'run-' + crypto.randomUUID()));
    fs.writeFileSync(path.join(leased, 'unknown.dat'), 'preserve');
    owner(process.pid);
    assert.throws(() => recover(dir), /Active workspace/);
    owner(pid);
    fs.writeFileSync(path.join(leased, 'probe.busy'), String(process.pid));
    assert.throws(() => recover(dir), /Active workspace/);
    fs.writeFileSync(path.join(leased, 'probe.busy'), String(pid));
    assert.deepEqual(recover(dir), [slot]);
    assert.deepEqual(recover(dir), []);
    assert(fs.existsSync(other) && !fs.existsSync(leased));
    assert.equal(fs.readFileSync(path.join(dir, 'interrupted-slots', slot, 'unknown.dat'), 'utf8'), 'preserve');
    fs.rmSync(dir, { recursive: true });
    fs.rmSync(path.join(scratch, 'current'), { recursive: true });

    const full = { head: 'full', layers: [] };
    const nes = { head: 'nes', baseline: 'full', layers: ['mynes'] };
    const pc = { head: 'pc', baseline: 'nes', layers: ['mypc110'] };
    const chain = clearBuild.acceptanceChain;
    assert.deepEqual(chain([pc, nes, full, { head: 'obsolete' }]), [pc, nes, full]);
    assert.deepEqual(chain([full, pc, nes]), [full]);
    assert.throws(() => chain([pc, full]), /Incomplete App acceptance chain/);

    const archive = path.join(scratch, 'archive-test');
    const keep = new Set();
    const plan = () => clearBuild.archivePlan(archive, keep, 10);
    const sampleRun = (started, rc = 0) => {
        const id = 'run-' + crypto.randomUUID();
        const dir = path.join(archive, id);
        fs.mkdirSync(dir, { recursive: true });
        fs.writeFileSync(path.join(dir, 'receipt.json'), JSON.stringify({ entry: 'delivery', started, rc }));
        return id;
    };
    const prior = sampleRun(1);
    const accepted = sampleRun(2);
    keep.add(accepted);
    sampleRun(11);
    const unknown = sampleRun(3);
    fs.writeFileSync(path.join(archive, unknown, 'guest.img'), 'preserve');
    const publication = sampleRun(4, 1);
    const release = path.join(archive, publication, 'release');
    fs.mkdirSync(release);
    assert.throws(plan, /Unsettled publication/);
    fs.writeFileSync(path.join(release, 'rolled-back'), '');
    fs.writeFileSync(path.join(release, 'probe'), '');
    fs.linkSync(path.join(release, 'probe'), path.join(release, 'probe.link'));
    assert.deepEqual(plan().map(row => row.id), [prior, publication].sort());
    assert(fs.existsSync(path.join(archive, prior)));
    fs.rmSync(archive, { recursive: true });
    const config = size => '[temp]\r\nPath=Z:\\nxvm\r\nMaxMB=' + size + '\r\n';
    for (const size of [1n, 65537n])
        assert.equal(temp.parse(config(size)).limit, size * 1024n ** 2n);
    for (const other of ['Z:\\runos', '..', 'Z:\\nxvm\\..', 'Z:\\nxvm-old'])
        assert.throws(() => temp.parse(config(1).replace('Z:\\nxvm', other)), /temp.ini/);
    for (const other of ['0', '-1', '', '1.5'])
        assert.throws(() => temp.parse(config(other)), /temp.ini/);
    temp.checkCache(scratch);
    fs.writeFileSync(ordinary, 'pollution');
    assert.throws(() => temp.checkCache(scratch), /Non-cache/);
    fs.unlinkSync(ordinary);
    const tree = path.join(build, '.ninja', name);
    const testDir = path.join(tree, 'test-app-example-unit');
    const sample = '.ninja/' + name + '/test-app-example-unit/fixture.nes';
    run(['run-example'], 'receipts');
    fs.mkdirSync(path.dirname(tree));
    fs.mkdirSync(tree);
    fs.mkdirSync(testDir);
    try {
        assert.equal(temp.check(scratch), 0n);
        fs.writeFileSync(path.join(build, sample), 'x');
        assert.equal(temp.check(scratch), 1n);
        fs.writeFileSync(path.join(build, sample), 'fixture');
        assert.equal(temp.check(scratch), 7n);
        const digest = crypto.createHash('sha256').update('fixture').digest('hex');
        const proof = ['--reviewed', digest + '=' + sample];
        run([sample, ...proof], 'persistent cache');
        run(['--test-output', sample], 'Unreviewed');
        run(['--test-output', sample + '.obj'], 'persistent cache');
        run(['--test-output', path.posix.dirname(sample)], 'persistent cache');
        run(['--test-output', '.ccache/stats'], 'persistent cache');
        const selected = ['--test-output', sample, ...proof];
        assert.equal(run(selected)[0].Deleted, false);
        assert.equal(run([...selected, '--apply', '--tasks-exited'])[0].Deleted, true);
    } finally {
        fs.rmSync(path.join(build, sample), { force: true });
        fs.rmdirSync(testDir);
        fs.rmdirSync(tree);
        fs.rmdirSync(path.dirname(tree));
    }
    const empty = temp.graphs(undefined, scratch).digest;
    fs.writeFileSync(ordinary, 'owned disposable fixture');
    assert.throws(() => temp.graphs(empty, scratch), /changed/);
    const review = temp.graphs(undefined, scratch);
    assert.deepEqual([...temp.graphs(review.digest, scratch)], [ordinary]);
    assert.equal(run([`${name}/ordinary.txt`])[0].Deleted, false);
    assert.ok(fs.existsSync(ordinary));
    run([`${name}/ordinary.txt`, '--apply'], 'task exit');
    for (const target of ['../outside', repository, '.', '.ccache.', '.ninja ', 'CCACHE~1', 'nul', `${name}/COM1.txt`]) {
        run([target], 'nonliteral');
    }
    for (const digit of ['\u00b9', '\u00b2', '\u00b3']) {
        run([`${name}/COM${digit}.txt`], 'nonliteral');
        run([`${name}/LPT${digit}`], 'nonliteral');
    }
    for (const target of ['.ccache', '.ninja/nested', '.tools/headless-run', 'archive/accepted', '.qualification-lock']) {
        run([target], 'persistent cache');
    }
    run([`${name}/ordinary.txt`, '--require-clean'], 'do not cover');
    run([`${name}/ordinary.txt`, name], 'Overlapping');
    fs.writeFileSync(media, 'synthetic media fixture');
    run([`${name}/ordinary.txt`, `${name}/fixture.img`, '--apply', '--tasks-exited'], 'Unreviewed');
    assert.ok(fs.existsSync(ordinary));
    const digest = crypto.createHash('sha256').update(fs.readFileSync(media)).digest('hex');
    const reviewed = ['--reviewed', `${digest}=${name}/fixture.img`];
    run([`${name}/fixture.img`, '--reviewed', `${'0'.repeat(64)}=${name}/fixture.img`], 'Unreviewed');
    fs.mkdirSync(git);
    run([name, ...reviewed], 'Git data');
    fs.rmdirSync(git);
    fs.symlinkSync(path.join(repository, 'src'), link, 'junction');
    assert.throws(() => temp.check(scratch), /Linked workspace entry/);
    if (process.env.NXVM_TEST_OUTPUT) {
        const policy = require.resolve('../../tools/shared/temp.js');
        const { execFileSync } = require('node:child_process');
        assert.equal(execFileSync(process.execPath, [policy], { windowsHide: true, encoding: 'utf8' }).trim(),
            temp.root.replaceAll('\\', '/'));
        assert.throws(() => execFileSync(process.execPath, [policy], { windowsHide: true,
            env: { ...process.env, NXVM_TEST_OUTPUT: scratch }, stdio: 'pipe'
        }), /Unowned test output/);
    }
    run([name, ...reviewed], 'link/junction');
    run([name + '/ordinary.txt', name + '/junction', '--apply', '--tasks-exited'], 'link/junction');
    assert.equal(run([name + '/ordinary.txt'])[0].Files, 1);
    run([`${name}/junction/lib`], 'link/junction');
    fs.unlinkSync(link);
    const siblings = Array.from({ length: 51 }, (_, n) => path.join(scratch, 'dir & !var! ' + n));
    for (const dir of siblings) fs.mkdirSync(dir);
    try {
        assert.equal(run([name, ...reviewed])[0].Files, 2);
    } finally {
        for (const dir of siblings) fs.rmdirSync(dir);
    }
    const results = run([`${name}/ordinary.txt`, `${name}/fixture.img`, '--apply', '--tasks-exited', ...reviewed]);
    assert.equal(results.length, 2);
    assert.ok(results.every(result => result.Deleted));
    assert.ok(!fs.existsSync(ordinary) && !fs.existsSync(media));
    run([name, '--apply', '--tasks-exited']);
    assert.ok(!fs.existsSync(scratch));
    console.log('Build cleanup contract: OK');
} finally {
    if (fs.lstatSync(link, { throwIfNoEntry: false })) fs.unlinkSync(link);
    if (fs.existsSync(git)) fs.rmdirSync(git);
    for (const file of [ordinary, media]) fs.rmSync(file, { force: true });
    if (fs.existsSync(scratch)) fs.rmdirSync(scratch);
}
