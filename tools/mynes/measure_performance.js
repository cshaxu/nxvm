'use strict';

// JS owns the selected workload matrix, paired CSV evidence and exact argv.
// The native diagnostic reads Win32 affinity and completed process CPU time;
// the verified headless-run supervisor owns its deadline and process tree.
const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');
const { spawnSync } = require('node:child_process');
const root = path.resolve(__dirname, '../..');
const workloads = ['smb1', 'drmario', 'jackal', 'smb2', 'smb3', 'tmnt3'];
const modes = ['graphics', 'text'];
const check = (condition, message) => { if (!condition) throw new Error(message); };
const digest = file => createHash('sha256').update(fs.readFileSync(file)).digest('hex').toUpperCase();

function parseCsv(text) {
    const rows = [];
    let row = [], cell = '', quoted = false;
    text = text.replace(/^\uFEFF/, '');
    for (let index = 0; index < text.length; index++) {
        const value = text[index];
        if (value === '"') {
            if (quoted && text[index + 1] === '"') { cell += '"'; index++; }
            else quoted = !quoted;
        } else if (!quoted && (value === ',' || value === '\r' || value === '\n')) {
            row.push(cell); cell = '';
            if (value !== ',') {
                if (value === '\r' && text[index + 1] === '\n') index++;
                rows.push(row); row = [];
            }
        } else cell += value;
    }
    check(!quoted, 'Unterminated CSV field');
    if (row.length || cell) { row.push(cell); rows.push(row); }
    const header = rows.shift();
    check(header?.length && new Set(header).size === header.length, 'Missing or duplicate CSV header');
    return rows.map(fields => {
        check(fields.length === header.length, 'CSV column count mismatch');
        return Object.fromEntries(header.map((name, index) => [name, fields[index]]));
    });
}

function csv(records) {
    const header = Object.keys(records[0]);
    const quote = value => `"${String(value).replace(/"/g, '""')}"`;
    return [header, ...records.map(record => header.map(name => record[name]))]
        .map(fields => fields.map(quote).join(',')).join('\r\n') + '\r\n';
}

function options(args) {
    const known = ['build-directory', 'asset-directory', 'output-directory', 'probe-executable',
        'process-probe', 'workloads', 'modes', 'processor-index', 'deadline-seconds'];
    const values = {};
    for (let index = 0; index < args.length; index += 2) {
        const name = args[index].slice(2);
        check(args[index].startsWith('--') && known.includes(name) && args[index + 1] && !Object.hasOwn(values, name),
            `Expected a unique --option value: ${args[index]}`);
        values[name] = args[index + 1];
    }
    for (const field of ['build-directory', 'asset-directory', 'output-directory']) check(values[field], `Missing --${field}`);
    values.workloads = values.workloads ? values.workloads.split(',') : workloads;
    values.modes = values.modes ? values.modes.split(',') : modes;
    check(values.workloads.every(name => workloads.includes(name)), 'Unknown workload');
    check(values.modes.every(mode => modes.includes(mode)), 'Unknown mode');
    values.processor = Number(values['processor-index'] ?? 0);
    values.deadline = Number(values['deadline-seconds'] ?? 60);
    check(Number.isInteger(values.processor) && values.processor >= 0 && values.processor <= 62, 'Processor index must be 0-62');
    check(Number.isInteger(values.deadline) && values.deadline > 0 && values.deadline <= 2147483, 'Deadline must be a positive bounded number of seconds');
    return values;
}

function withinBuild(file) {
    const buildRoot = fs.realpathSync(path.join(root, 'build'));
    const absolute = path.resolve(file);
    let ancestor = absolute;
    while (!fs.existsSync(ancestor)) ancestor = path.dirname(ancestor);
    const resolved = path.resolve(fs.realpathSync(ancestor), path.relative(ancestor, absolute));
    const relative = path.relative(buildRoot, resolved);
    check(relative && relative !== '..' && !relative.startsWith(`..${path.sep}`) && !path.isAbsolute(relative),
        'Performance output and reference probes must be beneath the repository build directory');
    return resolved;
}

function measure(values) {
    check(process.platform === 'win32', 'Native process measurement requires Windows');
    const build = fs.realpathSync(values['build-directory']);
    const assets = fs.realpathSync(values['asset-directory']);
    const output = withinBuild(values['output-directory']);
    const cache = fs.readFileSync(path.join(build, 'CMakeCache.txt'), 'utf8');
    check(/^CMAKE_BUILD_TYPE:[^=]+=Release\r?$/m.test(cache) && /^REPOSITORY_BUILD_NXVM:[^=]+=OFF\r?$/m.test(cache),
        'Use an optimized MyNES-only cache, not a mixed or Debug baseline');
    const executable = values['probe-executable'] ? withinBuild(fs.realpathSync(values['probe-executable'])) :
        path.join(build, 'test-dll-nes-diagnostic/dll-nes-test-diagnostic-performance-probe.exe');
    const processProbe = values['process-probe'] ? withinBuild(fs.realpathSync(values['process-probe'])) :
        path.join(build, 'test-dll-nes-diagnostic/dll-nes-test-diagnostic-performance-process.exe');
    check(fs.statSync(executable).isFile() && fs.statSync(processProbe).isFile(), 'Build the performance diagnostic targets first');
    const lookup = spawnSync(require('../shared/cmake.js').cmake, ['-DHEADLESS_RUN_PRINT_PATH=ON', '-P', path.join(root, 'tools/shared/headless_run.cmake')],
        {encoding:'utf8', windowsHide:true, timeout:30000});
    check(lookup.status === 0, lookup.error?.message || lookup.stderr || 'Verified headless-run lookup failed');
    const supervisor = lookup.stdout.trim();
    fs.mkdirSync(output, {recursive:true});
    const scratch = require('../shared/workspace.js').fixture('process-times');
    const records = [];
    try {
        let invocation = 0;
        for (const name of values.workloads) {
            const rom = path.join(assets, `${name}.nes`);
            const identity = digest(rom);
            for (const mode of modes.filter(mode => values.modes.includes(mode))) {
                const stdout = path.join(output, `${name}-${mode}.csv`);
                const stderr = path.join(output, `${name}-${mode}.error.txt`);
                const metrics = path.join(scratch, `${invocation++}.json`);
                const result = spawnSync(supervisor, ['--tray=false', '--timeout', `${values.deadline}s`, '--stdout', stdout, '--stderr', stderr,
                    '--', require('../shared/desktop.js').desktop(), processProbe, String(values.processor), metrics, executable, rom, mode],
                {encoding:'utf8', windowsHide:true, timeout:values.deadline * 1000 + 10000});
                check(result.status !== 124 && !result.error, `${name}/${mode} benchmark exceeded its deadline or could not start`);
                check(result.status === 0, `${name}/${mode} benchmark failed: ${fs.existsSync(stderr) ? fs.readFileSync(stderr, 'utf8') : result.stderr}`);
                const cpu = JSON.parse(fs.readFileSync(metrics, 'utf8'));
                check(cpu.exit_code === 0 && Number.isFinite(cpu.cpu_ms) && cpu.cpu_ms >= 0, 'Invalid native CPU-time evidence');
                const rows = parseCsv(fs.readFileSync(stdout, 'utf8'));
                check(rows.length === 5, `${name}/${mode} did not complete its five fixed rounds`);
                for (const row of rows) {
                    check(row.scope === 'core+conversion' && row.frames === '120', 'Unexpected measurement scope or guest frame count');
                    Object.assign(row, {workload:name, rom_sha256:identity, processor_index:values.processor, probe_cpu_ms:cpu.cpu_ms});
                    if (mode === 'text' && values.modes.includes('graphics')) {
                        const paired = records.find(record => record.workload === name && record.mode === 'graphics' && record.round === row.round);
                        check(paired && ['cycles', 'instructions', 'pcm_hash', 'state_hash'].every(field => row[field] === paired[field]),
                            `${name} guest state changed between output representations`);
                    }
                    records.push(row);
                }
                check(digest(rom) === identity, `${name} input changed during measurement`);
                console.log(`${name}/${mode}: five deterministic rounds complete`);
            }
        }
        fs.writeFileSync(path.join(output, 'baseline.csv'), csv(records), 'utf8');
    } finally {
        fs.rmSync(scratch, {recursive:true});
    }
    return records;
}

module.exports = { parseCsv, csv, options, measure };
if (require.main === module) {
    try { measure(options(process.argv.slice(2))); }
    catch (error) { console.error(error.message); process.exitCode = 1; }
}
