'use strict';

// Read-only review of an unchanged release. No cached verdict or suite launch.
const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');
const { spawnSync } = require('node:child_process');
const { sources } = require('./verification_work.js');
const verify = require('./verification_preflight.js');
const root = path.resolve(__dirname, '../..');
const sha = b => createHash('sha256').update(b).digest('hex');

function releases(git, evidence, head, units) {
    if (!/^docs\/nxvm\/etc\/evidence\/[a-z0-9-]+\.json$/.test(evidence))
        throw new Error('Expected a committed NXVM evidence JSON path');
    const data = git('show', head + ':' + evidence);
    const { releases, gates } = JSON.parse(data);
    for (const step of units) {
        const name = step.name.replace('-pair-', '-');
        if (gates?.[name]?.total !== step.count) throw new Error('Unit inventory count changed ' + name);
    }
    const { receiverFiles, receiverOwner } = require('../shared/impact.js');
    const expected = new Set(receiverFiles());
    const files = new Map();
    const config = 'assets/nxvm.ini';
    for (const row of releases) {
        const product = receiverOwner(row.path);
        const arch = /32\.(dll|exe)$/.test(row.path) ? 'x86' : 'x64';
        const kind = product === 'host' ? 'host' : row.path.endsWith('whp.dll') ? 'WHP' : 'software';
        if (!expected.delete(row.path) || row.product !== product ||
            row.arch !== arch || row.machine !== (arch === 'x86' ? 332 : 34404) ||
            row.backend !== kind || row.ini !== 'nxvm.ini')
            throw new Error('Invalid release row ' + row.path);
        if (files.has(config) && files.get(config) !== row.ini_sha256)
            throw new Error('Conflicting INI digests ' + config);
        files.set(config, row.ini_sha256);
        files.set(row.path, row.sha256);
    }
    if (expected.size || !files.has(config)) throw new Error('Incomplete release inventory');
    for (const name of fs.readdirSync(path.join(root, 'assets'))) {
        if (/\.(exe|dll|ini)$/i.test(name) && !files.has('assets/' + name))
            throw new Error('Unexpected release assets/' + name);
    }
    const tracked = git('ls-tree', head, '--', ...files.keys());
    for (const [name, expectedHash] of files) {
        const local = path.join(root, name);
        if (fs.realpathSync(local) !== local) throw new Error('Redirected release ' + name);
        const bytes = fs.readFileSync(local);
        if (sha(bytes) !== expectedHash) throw new Error('Evidence mismatch ' + name);
        const blob = createHash(head.length === 40 ? 'sha1' : 'sha256')
            .update('blob ' + bytes.length + '\0').update(bytes).digest('hex');
        if (!tracked.includes(' blob ' + blob + '\t' + name + '\n'))
            throw new Error('Committed bytes differ ' + name);
    }
    return { evidence, evidenceSha256: sha(data), binaries: releases.length, files: files.size };
}

module.exports = function review(dir, evidence, readStep) {
    const report = { diagnosticOnly: true, dir, units: [], commands: [], manifests: [] };
    const start = performance.now();
    function run(exe, ...args) {
        const t = performance.now();
        const p = spawnSync(exe, args, { cwd: root, timeout: 120000, maxBuffer: 16 * 1024 * 1024,
            encoding: 'utf8', windowsHide: true });
        report.commands.push({ exe, args, status: p.status, ms: Math.round(performance.now() - t),
            stdoutSha256: sha(p.stdout || ''), stderrSha256: sha(p.stderr || '') });
        if (p.stderr) process.stderr.write(p.stderr);
        if (p.error || p.status !== 0) throw p.error || new Error(exe + ' failed: ' + p.status);
        return p.stdout;
    }
    const git = (...args) => run('git', '--no-optional-locks', ...args);
    const head = () => git('rev-parse', 'HEAD').trim();
    try {
        report.head = head();
        for (const width of ['x64', 'x86']) {
            const { cases, tree, ...step } = readStep(dir, width + '-pair-unit', '');
            const target = path.join(root, 'build/.ninja/gcc-' + width + '-release');
            if (!tree || path.resolve(tree) !== target || !step.covered.includes('xml'))
                throw new Error('Wrong unit tree or missing XML digest for ' + width);
            report.units.push({ ...step, count: cases.size, namesSha256: sha(JSON.stringify([...cases.keys()].sort())) });
        }
        report.release = releases(git, evidence, report.head, report.units);
        const frozen = ['lib', 'kvm', 'emulator', 'x86-debug', 'ibmpc-product'];
        const paths = pkg => ['src/' + pkg, 'test/' + pkg];
        const baseline = require('./shared_baseline.json');
        for (const dir of frozen.flatMap(paths)) {
            const tree = baseline.trees[dir];
            if (!tree || git('rev-parse', 'HEAD:' + dir).trim() !== tree)
                throw new Error('Unexpected shared tree: ' + dir);
        }
        git('diff', '--exit-code', 'HEAD', '--', ...frozen.flatMap(paths));
        for (const pkg of [...frozen, 'x86-core-base', 'x86-core-soft', 'x86-core-whp', 'nxvm-hardware', 'nxvm-machine', 'nxvm-product']) {
            for (const directory of paths(pkg)) {
                const result = verify(sources(directory), name => fs.readFileSync(path.join(root, directory, name)));
                report.manifests.push({ directory, ...result });
            }
        }
        run(require('../shared/cmake.js').cmake, '-DREPOSITORY_ROOT=.', '-DPRODUCT=nxvm', '-P', 'tools/shared/verify_documentation_governance.cmake');
        run(require('../shared/cmake.js').cmake, '-DREPOSITORY_ROOT=.', '-P', 'test/tools/verify_line_endings.cmake');
        if (head() !== report.head) throw new Error('HEAD changed during review');
    } catch (error) {
        report.error = error.message;
        process.exitCode = 1;
    }
    report.ms = Math.round(performance.now() - start);
    console.log(JSON.stringify(report, null, 2));
};
