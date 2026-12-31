'use strict';

// Diagnostic scheduling trial only. Never launch a command taken from a log.
const fs = require('node:fs');
const path = require('node:path');
const { availableParallelism } = require('node:os');
const { createHash } = require('node:crypto');
const { spawnSync } = require('node:child_process');
const { readCases, readStep, registrations, underBuild } = require('./verification_audit.js');
const root = path.resolve(__dirname, '../..');
const build = path.join(root, 'build');
const widths = ['x64', 'x86'];
const allowed = ['control_flow', 'mode_transition', 'flags', 'transfer',
    'nominal_transfer', 'segment', 'bit_field', 'escape'];
const expanded = [...allowed, 'emulation', 'software_entry', 'multiply_divide', 'block_transfer',
    'decimal', 'conditional_repeat', 'alu', 'stack', 'shift_rotate', 'form_admission',
    'packed_bcd', 'memory_transfer', 'interrupt', 'bit_nibble', 'native', 'port_transfer',
    'software_arbitration', 'bus_lock', 'elapsed'];
const sha = data => createHash('sha256').update(data).digest('hex');

function outputs(xml) {
    const result = new Map();
    for (const [, name, body] of xml.toString('utf8').matchAll(/<testcase name="([^"]+)"[^>]*>([\s\S]*?)<\/testcase>/g)) {
        const text = body.match(/<system-out>([\s\S]*?)<\/system-out>/)?.[1];
        if (text) result.set(name, sha(text.replaceAll('\r\n', '\n')));
    }
    return result;
}

function plan(dir, all = false, binaries) {
    const rows = [];
    for (const width of widths) {
        const tree = path.join(build, '.ninja', 'gcc-' + width + '-release');
        const pkg = path.join(tree, 'test/x86-core-soft');
        const step = readStep(dir, width + '-unit', '', { includeXml: true });
        const reference = outputs(step.xml);
        if (!step.tree || path.resolve(step.tree) !== tree) throw new Error('Wrong Release tree');
        const tests = registrations(pkg);
        for (const suffix of all ? expanded : allowed) {
            const test = 'cpu_v30_' + suffix;
            const id = 'x86-core-soft.cpu/' + test;
            const row = tests.get(id);
            const target = 'x86-core-soft-test-cpu-' + test;
            const exe = path.join(pkg, target + '.exe');
            const timeout = row?.properties.match(/^PROPERTIES +LABELS "unit;x86-core-soft" TIMEOUT "(30|90)"$/);
            if (!step.cases.has(id) || !reference.has(id) || !timeout || row.args || path.resolve(row.exe) !== exe ||
                row.cwd !== path.join(pkg, 'test', target) || fs.realpathSync(exe) !== exe)
                throw new Error('Unreviewed command, properties or location for ' + id);
            const bytes = fs.readFileSync(exe);
            const pe = bytes.readUInt32LE(60);
            if (bytes.readUInt16LE() !== 0x5a4d || bytes.readUInt32LE(pe) !== 0x4550 ||
                bytes.readUInt16LE(pe + 4) !== (width === 'x64' ? 0x8664 : 0x14c))
                throw new Error('Wrong executable width ' + id);
            if (binaries) binaries.set(width + '-' + test, bytes);
            rows.push({ width, name: width + '.' + id, local: width + '-' + test, exe: path.relative(root, exe),
                timeout: Number(timeout[1]), seconds: step.cases.get(id),
                output: reference.get(id), sha256: sha(bytes) });
        }
    }
    return rows.sort((a, b) => b.seconds - a.seconds || a.name.localeCompare(b.name));
}

function schedule(rows, slots) {
    const loads = Array(slots).fill(0);
    for (const row of rows) loads[loads.indexOf(Math.min(...loads))] += row.seconds;
    return Math.max(...loads);
}

// A list schedule is an estimate. Extra slots can have diminishing returns
// or even make it worse. Use the smallest count within 2% of the best time.
function budgets(rows, limit) {
    if (!Number.isInteger(limit) || limit < 2 || limit > 8) throw new Error('Expected 2 to 8 slots');
    const lanes = widths.map(w => rows.filter(r => r.width === w));
    const work = rows.reduce((sum, r) => sum + r.seconds, 0);
    const tail = Math.max(...rows.map(r => r.seconds));
    const estimates = [];
    for (let slots = 2; slots <= limit; slots++) {
        const pooled = schedule(rows, slots);
        const separate = lanes.reduce((sum, lane) => sum + schedule(lane, slots), 0);
        estimates.push({ slots, pooled, separate, lowerBound: Math.max(tail, work / slots) });
    }
    const best = Math.min(...estimates.map(e => e.pooled));
    const selected = estimates.find(e => e.pooled <= best * 1.02);
    return { selected, estimates };
}

function concurrency(log, jobs = 4) {
    const running = new Set();
    let peak = 0, overlap = false;
    for (const line of log.split(/\r?\n/)) {
        const start = line.match(/^\s*Start\s+\d+: (\S+)/);
        const finish = line.match(/^\s*\d+\/\d+ Test\s+#\d+: (\S+)/);
        if (start) {
            if (running.has(start[1])) throw new Error('Duplicate start');
            running.add(start[1]);
            peak = Math.max(peak, running.size);
            if (new Set([...running].map(name => name.split('.')[0])).size > 1) overlap = true;
        } else if (finish && !running.delete(finish[1])) throw new Error('Unexpected finish');
    }
    if (running.size || !peak || peak > jobs) throw new Error('Invalid slot trace');
    return { peak, overlap };
}

function prepare(folder, rows, label) {
    const cwd = path.join(folder, label);
    fs.mkdirSync(cwd);
    const lines = [];
    for (const row of rows) {
        const work = path.join(cwd, row.local);
        fs.mkdirSync(work);
        const file = path.join(folder, 'bin', row.local + '.exe').replaceAll('\\', '/');
        const local = work.replaceAll('\\', '/');
        lines.push('add_test(' + row.name + ' [=[' + file + ']=])',
            'set_tests_properties(' + row.name + ' PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT ' +
            row.timeout + ' WORKING_DIRECTORY [=[' + local + ']=])');
    }
    fs.writeFileSync(path.join(cwd, 'CTestTestfile.cmake'), lines.join('\n') + '\n');
    return cwd;
}

function trial(folder, rows, label, jobs) {
    const cwd = prepare(folder, rows, label);
    const args = ['--parallel', String(jobs), '--no-tests=error', '--output-on-failure',
        '--output-junit', 'result.xml'];
    const t = performance.now();
    const launcher = require('../shared/desktop.js').desktop();
    const p = spawnSync(launcher, [require('../shared/cmake.js').ctest, ...args], { cwd, timeout: 7200000, windowsHide: true });
    const ms = Math.round(performance.now() - t);
    const log = Buffer.concat([p.stdout || Buffer.alloc(0), p.stderr || Buffer.alloc(0)]);
    fs.writeFileSync(path.join(cwd, 'output.log'), log);
    const receipt = { label, command: [launcher, require('../shared/cmake.js').ctest, ...args], ms, status: p.status,
        signal: p.signal, log: sha(log) };
    try {
        if (p.error || p.status !== 0) throw p.error || new Error('CTest exit ' + p.status);
        const xml = fs.readFileSync(path.join(cwd, 'result.xml'));
        receipt.xml = sha(xml);
        const cases = readCases(xml, log.toString('utf8'));
        receipt.slots = concurrency(log.toString('utf8'), jobs);
        if (new Set(rows.map(r => r.width)).size > 1 && !receipt.slots.overlap)
            throw new Error('Missing cross-width overlap');
        const markers = outputs(xml);
        if (cases.size !== rows.length || rows.some(r => !cases.has(r.name)))
            throw new Error('Coverage changed');
        for (const row of rows) {
            if (markers.get(row.name) !== row.output) throw new Error('Output changed: ' + row.name);
            const work = path.join(cwd, row.local);
            if (fs.readdirSync(work).length || sha(fs.readFileSync(path.join(folder, 'bin', row.local + '.exe'))) !== row.sha256)
                throw new Error('Unexpected fixture write: ' + row.name);
        }
        receipt.cases = Object.fromEntries(cases);
        return receipt;
    } catch (error) {
        receipt.error = error.message;
        throw error;
    } finally {
        fs.writeFileSync(path.join(cwd, 'receipt.json'), JSON.stringify(receipt));
    }
}

function main([dir, ...args]) {
    const modes = args.filter(arg => arg === '--pool' || arg === '--pilot');
    const limits = args.filter(arg => /^--slots=[2-4]$/.test(arg));
    const all = args.includes('--v30');
    if (!dir || modes.length > 1 || limits.length > 1 ||
        args.length !== modes.length + limits.length + Number(all))
        throw new Error('usage: node tools/nxvm/verification_parallel.js RECEIPTS [--v30] [--slots=2..4] [--pool|--pilot]');
    const mode = modes[0];
    const cap = limits.length ? Number(limits[0].slice(-1)) : 4;
    const binaries = mode ? new Map() : undefined;
    const rows = plan(underBuild(dir), all, binaries);
    const { selected, estimates } = budgets(rows, Math.min(availableParallelism(), cap));
    const jobs = selected.slots;
    const lanes = widths.map(w => rows.filter(r => r.width === w));
    const report = { diagnosticOnly: true, cap, jobs, rows, estimates, modelSeconds: selected };
    if (mode) {
        if (fs.realpathSync(build) !== build) throw new Error('Redirected build root');
        const folder = require('../shared/workspace.js').fixture('parallel');
        console.error('Trial directory ' + path.relative(root, folder));
        report.directory = path.relative(root, folder);
        fs.mkdirSync(path.join(folder, 'bin'));
        fs.writeFileSync(path.join(folder, 'plan.json'), JSON.stringify(report));
        for (const [local, bytes] of binaries) {
            fs.writeFileSync(path.join(folder, 'bin', local + '.exe'), bytes, { flag: 'wx' });
        }
        binaries.clear();
        report.runs = [];
        const pilot = mode === '--pilot';
        for (let i = 0; i <= (pilot ? 3 : 0); i++) {
            const order = !pilot ? [true] : i % 2 ? [true, false] : [false, true];
            for (const pooled of order) {
                const runs = pooled ? [trial(folder, rows, i + '-pool', jobs)] :
                    lanes.map((lane, k) => trial(folder, lane, i + '-' + widths[k], jobs));
                const times = runs.flatMap(r => Object.values(r.cases));
                const summary = { i, pooled, ms: runs.reduce((sum, r) => sum + r.ms, 0),
                    peak: Math.max(...runs.map(r => r.slots.peak)), overlap: runs.some(r => r.slots.overlap),
                    caseSeconds: times.reduce((a, b) => a + b, 0), tail: Math.max(...times) };
                report.runs.push(summary);
                console.error(JSON.stringify(summary));
            }
        }
        fs.writeFileSync(path.join(folder, 'summary.json'), JSON.stringify(report));
    }
    console.log(JSON.stringify(report, null, 2));
}

module.exports = { plan, schedule, budgets, outputs, concurrency, prepare };
if (require.main === module) {
    try {
        main(process.argv.slice(2));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
