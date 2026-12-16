'use strict';

// One process, one trusted source-only cohort. No previous receipt is an input.
const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');
const { execFileSync, spawnSync } = require('node:child_process');
const inventory = require('./verification_graph.js');
const root = path.resolve(__dirname, '../..');
const driver = 'tools/nxvm/verification_static.cmake';
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const hash = name => sha(fs.readFileSync(name));
const graphs = ['x64', 'x86'].map(width => 'build/.ninja/gcc-' + width + '-release/build.ninja');

// Re-review scripts, literal paths, success markers and both working
// directories before changing either pin. The lexical screen alone is not proof.
function plan(snapshot, cmake) {
    const rows = snapshot.rows.filter(r => r.group === 'literal-review');
    const signature = rows.map(r => [r.target, r.file, r.scriptSha256]);
    if (sha(JSON.stringify(signature)) !== '137ac54ab272a0a2352c0c175e56b1c345ea3bd0969968e171177a5b7c09f77d')
        throw new Error('Static cohort changed. Review scripts and run individual gates.');
    const base = root.replaceAll('\\', '/');
    const batch = snapshot.rows.find(r => r.target === 'verify-static-source-checks');
    if (batch && (batch.group !== 'static-batch' || batch.command !== cmake + ' -P ' + base + '/' + driver))
        throw new Error('Unexpected CMake batch command or mixed graph versions');
    for (const row of rows) {
        if (row.command !== cmake + ' -DPROJECT_SOURCE_DIR:PATH=' + base + ' -P ' + base + '/' + row.file)
            throw new Error('Unexpected CMake or arguments for ' + row.target);
    }
    return rows;
}

function verifyFiles(files) {
    for (const [name, expected] of files) {
        const local = path.resolve(root, name);
        if (fs.realpathSync(local) !== local || hash(local) !== expected)
            throw new Error('Input changed or redirected: ' + name);
    }
}

function accept(result, rows) {
    if (result.error || result.status !== 0)
        throw result.error || new Error('Static batch failed: ' + result.status);
    const markers = result.stdout.split(/\r?\n/).filter(s => /^-- (begin|passed) /.test(s));
    const expected = rows.flatMap(r => ['-- begin ' + r.target, '-- passed ' + r.target]);
    if (JSON.stringify(markers) !== JSON.stringify(expected))
        throw new Error('Incomplete or reordered static checks');
}

function run(report) {
    const cmake = execFileSync('where.exe', ['cmake.exe'], { encoding: 'utf8' }).split(/\r?\n/)[0];
    const files = new Map(graphs.map(file => [file, hash(path.join(root, file))]));
    files.set(cmake, hash(cmake));
    files.set(driver, 'c1e6a69914100c9afa9b000a293fba4cf3154caffb94bf16b5632c678690598e');
    const snapshot = inventory(true);
    const rows = plan(snapshot, cmake);
    for (const row of rows) files.set(row.file, row.scriptSha256);
    for (const [name, digest] of Object.entries(snapshot.inputHashes)) files.set(name, digest);
    verifyFiles(files);
    report.inputs = Object.keys(snapshot.inputHashes).length;
    report.targets = rows.map(row => row.target);
    report.identity = sha(JSON.stringify([root, process.platform, process.arch, [...files],
        rows.map(r => [r.x64, r.x86]), Object.entries(process.env).sort()]));
    report.command = ['cmake', '-P', driver];
    const t = performance.now();
    const result = spawnSync(cmake, report.command.slice(1), {
        cwd: root, encoding: 'utf8', windowsHide: true, timeout: 120000
    });
    report.batchMs = Math.round(performance.now() - t);
    report.status = result.status;
    report.stdoutSha256 = sha(result.stdout || '');
    report.stderrSha256 = sha(result.stderr || '');
    try {
        accept(result, rows);
        verifyFiles(files);
    } catch (error) {
        process.stderr.write((result.stdout || '') + (result.stderr || ''));
        throw error;
    }
    report.covered = { x64: rows.length, x86: rows.length };
}

module.exports = { plan, accept, verifyFiles };
if (require.main === module) {
    const start = performance.now();
    const report = { diagnosticOnly: true };
    try {
        if (process.argv.length !== 2) throw new Error('No arguments expected');
        run(report);
    } catch (error) {
        report.error = error.message;
        process.exitCode = 1;
    }
    report.ms = Math.round(performance.now() - start);
    console.log(JSON.stringify(report, null, 2));
}
