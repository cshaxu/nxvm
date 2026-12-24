'use strict';

// Diagnostic only. Never accepts a build-tree command or persists a verdict.
const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');
const { spawnSync } = require('node:child_process');
const { sources } = require('./verification_work.js');
const root = path.resolve(__dirname, '../..');
const digest = data => createHash('sha256').update(data).digest('hex').toUpperCase();
const manifest = 'MANIFEST.sha256';

function verify(names, read) {
    const remaining = new Set(names);
    if (!remaining.delete(manifest)) throw new Error('missing manifest');
    const data = read(manifest);
    if (data.includes(13)) throw new Error('manifest must use LF');
    const lines = data.toString('utf8').replace(/\n$/, '').split('\n');
    if (lines.shift() !== '# sha256-manifest-v1') throw new Error('invalid manifest header');
    let previous = '', bytes = 0;
    for (const line of lines) {
        const match = /^([A-F0-9]{64})  (.+)$/.exec(line);
        if (!match) throw new Error('invalid manifest line: ' + line);
        const [, expected, member] = match;
        if (previous === member) throw new Error('duplicate manifest path: ' + member);
        if (previous > member) throw new Error('unordered manifest path: ' + member);
        if (!remaining.delete(member)) throw new Error('missing source: ' + member);
        previous = member;
        const content = read(member);
        bytes += content.length;
        if (content.includes(13)) throw new Error('source must use LF: ' + member);
        if (digest(content) !== expected) throw new Error('manifest mismatch: ' + member);
    }
    if (remaining.size) throw new Error('manifest missing path: ' + remaining.values().next().value);
    return { members: lines.length, bytes, manifestSha256: digest(data) };
}

function run(args, report) {
    if (args.length && (args.length !== 1 || args[0] !== '--manifests'))
        throw new Error('usage: node tools/nxvm/verification_preflight.js [--manifests]');
    for (const pkg of ['x86-core-base', 'x86-core-soft', 'nxvm-hardware', 'nxvm-machine', 'nxvm-product']) {
        for (const side of ['src', 'test']) {
            const directory = side + '/' + pkg;
            const start = performance.now();
            try {
                const result = verify(sources(directory), name =>
                    fs.readFileSync(path.join(root, directory, name)));
                report.manifests.push({ directory, ...result, ms: Math.round(performance.now() - start) });
            } catch (error) {
                throw new Error(directory + ': ' + error.message);
            }
        }
    }
    if (args.length) return;
    const command = [require('../shared/cmake.js').cmake, '-P', 'tools/nxvm/verification_preflight.cmake'];
    const start = performance.now();
    const child = spawnSync(command[0], command.slice(1),
        { cwd: root, encoding: 'utf8', timeout: 120000, windowsHide: true });
    const output = child.stdout || '';
    const started = [...output.matchAll(/^-- preflight begin (.+)$/gm)].map(m => m[1]);
    const passed = [...output.matchAll(/^-- preflight passed (.+)$/gm)].map(m => m[1]);
    report.batch = { command, ms: Math.round(performance.now() - start), status: child.status,
        signal: child.signal, passed, stdoutSha256: digest(output) };
    if (child.stderr) process.stderr.write(child.stderr);
    if (child.error || child.status !== 0 || passed.length !== 19 || new Set(passed).size !== 19 ||
        started.length !== passed.length || started.some((name, i) => name !== passed[i])) {
        process.stderr.write(output);
        throw child.error || new Error('failed or incomplete boundary batch');
    }
}

module.exports = verify;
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
