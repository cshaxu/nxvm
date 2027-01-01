'use strict';

// Diagnostic only. Never accepts a build-tree command or persists a verdict.
const path = require('node:path');
const { createHash } = require('node:crypto');
const { spawnSync } = require('node:child_process');
const root = path.resolve(__dirname, '../..');
const digest = data => createHash('sha256').update(data).digest('hex').toUpperCase();
function run(args, report) {
    if (args.length && (args.length !== 1 || args[0] !== '--manifests'))
        throw new Error('usage: node tools/nxvm/verification_preflight.js [--manifests]');
    const command = [require('../shared/cmake.js').cmake, ...(args.length ? ['-DMANIFESTS_ONLY=ON'] : []), '-P', 'tools/nxvm/verification_preflight.cmake'];
    const start = performance.now();
    const child = spawnSync(command[0], command.slice(1),
        { cwd: root, encoding: 'utf8', timeout: 120000, windowsHide: true });
    const output = child.stdout || '';
    const started = [...output.matchAll(/^-- preflight begin (.+)$/gm)].map(m => m[1]);
    const passed = [...output.matchAll(/^-- preflight passed (.+)$/gm)].map(m => m[1]);
    report.manifests = passed.filter(name => name.startsWith('src/lib/verify_manifest '));
    report.batch = { command, ms: Math.round(performance.now() - start), status: child.status,
        signal: child.signal, passed, stdoutSha256: digest(output) };
    if (child.stderr) process.stderr.write(child.stderr);
    if (child.error || child.status !== 0 || passed.length !== (args.length ? 8 : 18) || new Set(passed).size !== passed.length ||
        started.length !== passed.length || started.some((name, i) => name !== passed[i])) {
        process.stderr.write(output);
        throw child.error || new Error('failed or incomplete boundary batch');
    }
}


if (require.main === module) {
    const start = performance.now();
    const report = { diagnosticOnly: true, args: process.argv.slice(2), manifests: [] };
    try {
        run(report.args, report);
    } catch (error) {
        report.error = error.message;
        process.exitCode = 1;
    }
    report.ms = Math.round(performance.now() - start);
    console.log(JSON.stringify(report, null, 2));
}
