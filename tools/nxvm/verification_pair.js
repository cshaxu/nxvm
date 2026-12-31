'use strict';

// One process, one trusted source-only cohort. No previous receipt is an input.
const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');
const { spawnSync } = require('node:child_process');
const inventory = require('./verification_graph.js');
const root = path.resolve(__dirname, '../..');
const driver = 'tools/nxvm/verification_static.cmake';
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const hash = name => sha(fs.readFileSync(name));
const graphs = ['x64', 'x86'].map(width => 'build/.ninja/gcc-' + width + '-release/build.ninja');

// Re-review scripts, literal paths, success markers and both working
// directories before changing either pin. The lexical screen alone is not proof.
function plan(snapshot) {
    const rows = snapshot.rows.filter(r => r.group === 'literal-review');
    const signature = rows.map(r => [r.target, r.file, r.scriptSha256]);
    if (sha(JSON.stringify(signature)) !== '72e103e042c3b3bc94f70b7f6957c2f9dbcd76866a9f505386dda6df12250dcd')
        throw new Error('Static cohort changed. Review scripts and run individual gates.');
    const argumentsOf = row => row.command.replace(/^(?:"[^"]+"|\S+)/, '');
    const base = root.replaceAll('\\', '/');
    const batch = snapshot.rows.find(r => r.target === 'verify-static-source-checks');
    if (batch && (batch.group !== 'static-batch' || argumentsOf(batch) !== ' -P ' + base + '/' + driver))
        throw new Error('Unexpected CMake batch command or mixed graph versions');
    for (const row of rows) {
        if (argumentsOf(row) !== ' -DPROJECT_SOURCE_DIR:PATH=' + base + ' -P ' + base + '/' + row.file)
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
    const { cmake } = require('../shared/cmake.js');
    const files = new Map(graphs.map(file => [file, hash(path.join(root, file))]));
    files.set(driver, 'c1e6a69914100c9afa9b000a293fba4cf3154caffb94bf16b5632c678690598e');
    const snapshot = inventory(true);
    const rows = plan(snapshot);
    for (const row of rows) files.set(row.file, row.scriptSha256);
    for (const [name, digest] of Object.entries(snapshot.inputHashes)) files.set(name, digest);
    verifyFiles(files);
    report.inputs = Object.keys(snapshot.inputHashes).length;
    report.targets = rows.map(row => row.target);
    report.identity = sha(JSON.stringify([root, process.platform, process.arch, [...files],
        rows.map(r => [r.x64, r.x86]), Object.entries(process.env).sort()]));
    report.command = [cmake, '-P', driver];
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

// The two CTest suites include the unmodified source checks before injection.
// Their success markers are reconciled by the same JUnit reader as native cases.
function joint(trees, requests, registrations) {
    for (const width of ['x64', 'x86']) {
        const dir = trees.get(width + '-default.repository').root;
        if (path.resolve(dir) !== path.dirname(path.resolve(root, graphs[width === 'x64' ? 0 : 1])))
            throw Error('Unreviewed qualification graph ' + dir);
    }
    const snapshot = inventory(true);
    const batch = plan(snapshot);
    const covered = new Set();
    const base = root.replaceAll('\\', '/');
    for (const [name, script, targets] of [
        ['ibmpc-hardware.cpu-bus-boundary-negative', 'cpu_bus', ['verify-core-cpu-pic-authority']],
        ['unit.fdc-boundary-negative', 'fdc', ['verify-fdc-state-machine-boundary', 'verify-dma-fdc-boundary']]
    ]) {
        const row = requests.find(r => r.owner === 'ibmpc-hardware' && r.expected.includes(name));
        if (!row) continue;
        const [tool, ...args] = registrations.get(row.id).get(name).command;
        if (args.join('\n') !== ['-DPROJECT_SOURCE_DIR=' + base, '-P',
            base + '/cmake/nxvm/tests/' + script + '_boundary_negative.cmake'].join('\n'))
            throw Error('Changed boundary invocation ' + name);
        for (const target of targets) {
            const gate = snapshot.rows.find(r => r.target === target);
            if (gate?.command?.replaceAll('\\', '/') !== tool + ' -DPROJECT_SOURCE_DIR:PATH=' + base + ' -P ' + base + '/' + gate.file)
                throw Error('Changed boundary command ' + target);
            covered.add(target);
        }
    }
    const roots = ['PROJECT_SOURCE_DIR:PATH', 'PROJECT_SOURCE_DIR', 'REPOSITORY_ROOT',
        'PROJECT_FIXTURE_SHAPES_SOURCE_DIR:PATH', 'PROJECT_TEST_TYPE_VOCABULARY_SOURCE_DIR']
        .map(key => '-D' + key + '=' + base);
    roots.push('-DREPOSITORY_ROOT=' + base + ' -DPRODUCT=nxvm');
    const common = [], separate = [];
    for (const row of snapshot.rows) {
        if (row.group === 'different-command') separate.push(row.target);
        else if (row.group === 'static-batch') continue;
        else if (!row.file || !roots.some(args => row.command?.endsWith(' ' + args + ' -P ' + base + '/' + row.file)))
            throw Error('Unreviewed check ' + row.target);
        else if (!covered.has(row.target)) common.push(row.target);
    }
    if (!separate.length || !common.length || !batch.length) throw Error('Incomplete paired checks');
    return { common, separate, boundaryUnits: [...covered] };
}

module.exports = { plan, accept, verifyFiles, joint };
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
