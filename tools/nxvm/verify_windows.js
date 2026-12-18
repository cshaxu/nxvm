'use strict';

// CTest discovery, JUnit reconciliation and per-command evidence share one clock.
// This runner covers the root gates. It never publishes or certifies owner media.
const fs = require('node:fs');
const path = require('node:path');
const { execFileSync, spawnSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const { Worker, isMainThread, workerData } = require('node:worker_threads');
const { readCases, readStep } = require('./verification_audit.js');
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const read = file => fs.readFileSync(file, 'utf8');
const seconds = start => Math.round(performance.now() - start) / 1000;
const capture = (exe, args) => execFileSync(exe, args,
    { encoding: 'utf8', timeout: 30000, windowsHide: true }).trim();

function inventory(log) {
    const names = [...log.matchAll(/^\s*Test\s+#\d+: (\S+)\s*$/gm)].map(m => m[1]);
    if (!names.length || new Set(names).size !== names.length ||
        Number(log.match(/Total Tests:\s*(\d+)/)?.[1]) !== names.length)
        throw new Error('Empty, duplicate or incomplete CTest plan');
    return names;
}

function reconcile(names, xml, log) {
    const results = readCases(xml, log);
    if (results.size !== names.length || names.some(n => !results.has(n)))
        throw new Error('CTest selection changed during execution');
    return [...results].sort((a, b) => b[1] - a[1])[0];
}

function execute(dir, name, args, testNames, timeout) {
    const file = path.join(dir, name);
    const start = performance.now();
    const discovery = timeout !== undefined;
    const fd = fs.openSync(file + '.log', 'wx');
    let child;
    try {
        // CTest flushes thousands of small writes during verbose discovery.
        // Bound the captured plan. Long builds and tests stream their progress.
        child = spawnSync(args[0], args.slice(1), { windowsHide: true, timeout,
            maxBuffer: 16 * 1024 * 1024, stdio: discovery ? 'pipe' : ['ignore', fd, fd] });
        if (discovery) {
            if (child.stdout) fs.writeFileSync(fd, child.stdout);
            if (child.stderr) fs.writeFileSync(fd, child.stderr);
        }
    } finally {
        fs.closeSync(fd);
    }
    const log = read(file + '.log');
    const row = { name, args, elapsed: seconds(start), rc: child.status,
        sha256: sha(fs.readFileSync(file + '.log')) };
    try {
        if (child.error) throw child.error;
        if (child.status !== 0) throw new Error(name + ' exited ' + child.status);
        if (testNames) {
            const xml = fs.readFileSync(file + '.xml');
            row.junit = sha(xml);
            row.total = testNames.length;
            row.bad = [];
            row.slowest = reconcile(testNames, xml, log);
        }
        return log;
    } catch (error) {
        row.error = error.message;
        throw error;
    } finally {
        fs.writeFileSync(file + '.json', JSON.stringify(row, null, 2));
        console.log(name, row.elapsed, 's', row.error || 'OK');
    }
}

function suite(dir, supervisor, tree, name, selection, jobs, deadline) {
    const args = [require('../shared/cmake.js').ctest, '--test-dir', tree, ...selection];
    // -N only enumerates tests. Keep the supervisor for actual process trees.
    const plan = inventory(execute(dir, name + '-list', [...args, '-N', '-V'],
        undefined, Number(deadline) * 1000));
    execute(dir, name, [supervisor, '--tray=false', '--timeout', deadline + 's', '--',
        ...args, '--parallel', String(jobs), '--no-tests=error', '--output-on-failure',
        '--output-junit', path.join(dir, name + '.xml')], plan);
}

const releaseTree = width => 'build/.ninja/gcc-' + width + '-release';

function build(dir, supervisor, width, jobs) {
    const tree = releaseTree(width);
    const whp = width === 'x64';
    const compiler = whp ? 'gcc' : process.env.NXVM_I686_GCC || 'i686-w64-mingw32-gcc';
    const cc = path.isAbsolute(compiler) ? compiler : capture('where.exe', [compiler]).split(/\r?\n/)[0];
    const configure = [require('../shared/cmake.js').cmake, '-S', '.', '-B', tree, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
        '-DCMAKE_C_COMPILER=' + cc.replaceAll('\\', '/'), '-DPROJECT_ARTIFACT_ARCHITECTURE=' + width,
        '-DREPOSITORY_BUILD_NXVM=ON', '-DREPOSITORY_BUILD_MYNES=ON', '-DREPOSITORY_BUILD_MYRAIDENII=ON',
        '-DREPOSITORY_BUILD_RUNOS=OFF', '-DREPOSITORY_BUILD_WHP=' + (whp ? 'ON' : 'OFF'),
        '-DPROJECT_VERIFY_DEPENDENCY_DAG=ON', '-DREPOSITORY_USE_CCACHE=ON',
        '-DNXVM_PRODUCT_PROFILE=default-pc-at-80386-1440k-hdd'];
    execute(dir, width + '-configure', [supervisor, '--tray=false', '--timeout', '7200s', '--', ...configure]);
    const targets = ['build-unit-tests', 'verify-current-specialized-gates',
        'myraidenii-selected-set-startup-probe', 'myraidenii-selected-set-product-console-smoke',
        'mynes-machine-owner-rom-probe', 'mynes-controller-input-probe', 'mynes-performance-probe'];
    if (whp) targets.push('build-integration-tests', 'myob300-desktop-native', 'nxvm-private-desktop');
    execute(dir, width + '-build', [supervisor, '--tray=false', '--timeout', '7200s', '--',
        require('../shared/cmake.js').cmake, '--build', tree, '--parallel', String(jobs), '--target', ...targets]);
    readStep(dir, width + '-build', '', { requireMarkers: true });
}

function buildWorker(args, file = __filename) {
    return new Promise((resolve, reject) => {
        const worker = new Worker(file, { workerData: args });
        worker.once('error', reject);
        worker.once('exit', code => code ? reject(new Error('Build worker exited ' + code)) : resolve());
    });
}

async function buildGroup(dir, supervisor, serial, tasks, launch = buildWorker) {
    if (serial) {
        for (const task of tasks) await launch([dir, supervisor, task, 8]);
        return;
    }
    // Drain all writers even if one fails. No tree may enter CTest early.
    const jobs = Math.floor(8 / tasks.length);
    const results = await Promise.allSettled(tasks.map(task => launch([dir, supervisor, task, jobs])));
    for (const result of results) if (result.status === 'rejected') throw result.reason;
}

async function main(args) {
    const start = performance.now();
    const serial = args.includes('--serial');
    const profiles = args.includes('--profiles');
    if (args.length !== 1 + Number(serial) + Number(profiles) || !/^[a-z][a-z0-9-]*$/.test(args[0]))
        throw new Error('Usage: tools\\verify.cmd new-build-subdirectory [--serial] [--profiles]');
    const dir = path.resolve('build', args[0]);
    const supervisor = capture(require('../shared/cmake.js').cmake, ['-DHEADLESS_RUN_PRINT_PATH=ON', '-P', 'tools/shared/headless_run.cmake']);
    fs.mkdirSync(dir);
    const report = { head: capture('git', ['rev-parse', 'HEAD']), rootGatesOnly: !profiles, serial };
    try {
        await buildGroup(dir, supervisor, serial, ['x64', 'x86']);
        report.buildElapsed = seconds(start);
        for (const width of ['x86', 'x64']) {
            const tree = releaseTree(width);
            const cache = read(tree + '/CMakeCache.txt');
            const deadline = cache.match(/^PROJECT_UNIT_TEST_DEADLINE_SECONDS:STRING=([1-9]\d*)\r?$/m)[1];
            suite(dir, supervisor, tree, width + '-unit', ['-L', '^unit$'], 8, deadline);
            if (width === 'x64')
                suite(dir, supervisor, tree, 'x64-integration', ['-L', '^integration$'], 1, deadline);
        }
        report.rootElapsed = seconds(start);
        if (profiles) await require('./verify_profiles.js')(dir, supervisor, serial);
        if (capture('git', ['rev-parse', 'HEAD']) !== report.head) throw new Error('HEAD changed');
        report.passed = true;
    } finally {
        report.elapsed = seconds(start);
        fs.writeFileSync(path.join(dir, 'root.json'), JSON.stringify(report, null, 2));
    }
}

module.exports = { inventory, reconcile, suite, execute, buildGroup, buildWorker };
if (require.main === module) {
    if (isMainThread) main(process.argv.slice(2)).catch(error => {
        console.error(error);
        process.exitCode = 1;
    });
    else build(...workerData);
}
