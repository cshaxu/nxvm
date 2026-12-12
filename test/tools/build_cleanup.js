'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const { spawnSync } = require('node:child_process');
const repository = path.resolve(__dirname, '../..');
const build = path.join(repository, 'build');
const tool = path.join(repository, 'tools/shared/clear_build.js');
const scratch = fs.mkdtempSync(path.join(build, 'cleanup-contract-'));
const name = path.basename(scratch);
const ordinary = path.join(scratch, 'ordinary.txt');
const media = path.join(scratch, 'fixture.img');
const git = path.join(scratch, '.git');
const link = path.join(scratch, 'junction');

function run(args, expected) {
    const child = spawnSync(process.execPath, [tool, ...args], { encoding: 'utf8', windowsHide: true });
    if (child.error) throw child.error;
    if (expected) {
        assert.notEqual(child.status, 0);
        assert.match(child.stderr, new RegExp(expected));
    } else {
        assert.equal(child.status, 0, child.stderr);
        return child.stdout.trim().split(/\r?\n/).map(line => JSON.parse(line));
    }
}

try {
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
    run([`${name}/junction/lib`], 'link/junction');
    fs.unlinkSync(link);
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
