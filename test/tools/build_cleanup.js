'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const clearBuild = require('../../tools/shared/clear_build.js');
const repository = path.resolve(__dirname, '../..');
const build = path.join(repository, 'build');
const scratch = path.join(build, 'cleanup-contract');
fs.mkdirSync(scratch);
const name = path.basename(scratch);
const ordinary = path.join(scratch, 'ordinary.txt');
const media = path.join(scratch, 'fixture.img');
const git = path.join(scratch, '.git');
const link = path.join(scratch, 'junction');

function run(args, expected) {
    const results = [];
    const execute = () => clearBuild(args, row => results.push(row));
    if (expected) assert.throws(execute, new RegExp(expected));
    else execute();
    return results;
}

try {
    const tree = path.join(build, '.ninja', name);
    const testDir = path.join(tree, 'test-app-example-unit');
    const sample = '.ninja/' + name + '/test-app-example-unit/fixture.nes';
    fs.mkdirSync(tree);
    fs.mkdirSync(testDir);
    try {
        fs.writeFileSync(path.join(build, sample), 'fixture');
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
    }
    fs.writeFileSync(ordinary, 'owned disposable fixture');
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
    for (const target of ['.ccache', '.ninja/nested', '.tools/headless-run']) {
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
