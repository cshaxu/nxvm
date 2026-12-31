'use strict';

// Use CTest metadata and the same JUnit proof for every Windows graph.
const fs = require('node:fs');
const path = require('node:path');
const { execFile, spawn, spawnSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const seconds = start => Math.round(performance.now() - start) / 1000;

function check(condition, message) {
    if (!condition) throw new Error(message);
}

const boundaryMarkers = new Map([
    ['ibmpc-hardware.cpu-bus-boundary-negative', [
        'CPU/PIC lifecycle and chip boundary: OK', 'baseline and eight orthogonal controls pass',
        'five negative controls pass', 'four dependency-class controls pass']],
    ['unit.fdc-boundary-negative', [
        'FDC-STATE-MACHINE-BOUNDARY:OK', 'DMA-FDC-BOUNDARY:OK', 'baseline and seven negative controls pass']],
    ['x86-core-soft.cpu/instructions-boundary', [
        'CPU host arithmetic boundary: OK', 'CPU decode admission boundary: OK',
        'CPU address/span owner boundary: OK', 'CPU stack frame owner boundary: OK']]
]);

// Limited to the project's CTest JUnit dialect. Ignore escaped program output.
function readCases(xml, log, failed) {
    const text = xml.toString('utf8');
    const header = text.match(/^\s*(?:<\?xml[^>]*>\s*)?<testsuite\s[^>]*>/)?.[0];
    check(header && /<\/testsuite>\s*$/.test(text), 'incomplete CTest suite');
    for (const field of ['disabled', 'skipped'])
        check(header.split(/\s+/).includes(field + '="0"'), 'nonzero or missing ' + field);
    const total = Number(header.match(/\btests="(\d+)"/)?.[1]);
    const count = Number(header.match(/\bfailures="(\d+)"/)?.[1]);
    if (!failed) check(count === 0, 'nonzero or missing failures');
    check(total > 0 && (!failed || count > 0 && count <= total) &&
        !/<(?:skipped|error)\b/.test(text) && [...text.matchAll(/<failure\b/g)].length === count,
        'empty or failed suite');
    // CTest 4.4 omits the zero-failure clause on success.
    const summaries = [...log.matchAll(/^(\d+)% tests passed(?:, (\d+) tests failed)? out of (\d+)\s*$/gm)];
    check(summaries.length === 1 && Number(summaries[0][3]) === total &&
        Number(summaries[0][2] || 0) === count && (failed || summaries[0][1] === '100'), 'log count mismatch');
    const times = new Map();
    for (const [, tag, body] of text.matchAll(/(<testcase\s[^>]*>)([\s\S]*?)<\/testcase>/g)) {
        const name = tag.match(/\sname="([^"]+)"/)?.[1];
        const seconds = Number(tag.match(/\stime="([\d.eE+-]+)"/)?.[1]);
        const bad = /\sstatus="fail"/.test(tag);
        check(name && !times.has(name) && Number.isFinite(seconds) && seconds >= 0,
            'duplicate or invalid case ' + name);
        if (bad) {
            check(failed && body.includes('<failure message="Failed"/>'), 'unrecoverable failure');
            failed.add(name);
        } else check(/\sstatus="run"/.test(tag) && !/<failure\b/.test(body), 'not a pass');
        if (!bad && boundaryMarkers.has(name))
            for (const marker of boundaryMarkers.get(name))
                check(body.includes(marker), name + ' missing ' + marker);
        times.set(name, seconds);
    }
    check(times.size === total && text.split('</testcase>').length === total + 1,
        'incomplete case list');
    const passed = [...log.matchAll(/^\s*\d+\/\d+ Test\s+#\d+: (\S+)\s+\.*\s+Passed\s+[\d.]+ sec\s*$/gm)]
        .map(match => match[1]);
    check(passed.length === total - count && new Set(passed).size === passed.length &&
        passed.every(name => times.has(name) && !failed?.has(name)), 'log and XML case names disagree');
    if (failed) {
        const errors = [...log.matchAll(/^\s*\d+\/\d+ Test\s+#\d+: (\S+)\s+\.*\s*\*\*\*Failed\s+[\d.]+ sec\s*$/gm)];
        check(failed.size === count && errors.length === count && new Set(errors.map(m => m[1])).size === count &&
            errors.every(m => failed.has(m[1])), 'failed names disagree');
    }
    return times;
}

function reconcile(names, xml, log, failed) {
    const results = readCases(xml, log, failed);
    if (results.size !== names.length || names.some(n => !results.has(n)))
        throw new Error('CTest selection changed during execution');
    return [...results].sort((a, b) => b[1] - a[1])[0];
}

function execute(dir, name, args, testNames, timeout) {
    const file = path.join(dir, name);
    const start = performance.now();
    const fd = fs.openSync(file + '.log', 'wx');
    let child;
    try {
        child = spawnSync(args[0], args.slice(1), { windowsHide: true, timeout,
            stdio: ['ignore', fd, fd] });
    } finally {
        fs.closeSync(fd);
    }
    return record(file, name, args, start, child, testNames).log;
}

// Capture CTest's small writes in memory and archive the exact bytes used
// for discovery. The callback runs after process and pipe closure.
async function captureInventory(dir, name, args) {
    const file = path.join(dir, name);
    const start = performance.now();
    const child = await new Promise(resolve => {
        execFile(args[0], args.slice(1), {
            windowsHide: true, timeout: 600000, maxBuffer: 16 * 1024 * 1024, encoding: 'buffer'
        }, (error, stdout, stderr) => resolve({
            error, status: error ? error.code : 0, bytes: stderr.length ? Buffer.concat([stdout, stderr]) : stdout
        }));
    });
    fs.writeFileSync(file + '.log', child.bytes, { flag: 'wx' });
    const { sha256, log } = record(file, name, args, start, child);
    return { source: JSON.parse(log), bytes: child.bytes, sha256 };
}

// Each native supervisor already owns a deadline and its descendant tree.
// Await closure without creating a Node worker for every CTest invocation.
async function executeBatch(dir, name, args, testNames, env) {
    const file = path.join(dir, name);
    const start = performance.now();
    const fd = fs.openSync(file + '.log', 'wx');
    let result;
    try {
        result = await new Promise(resolve => {
            const child = spawn(args[0], args.slice(1), {
                windowsHide: true, env, stdio: ['ignore', fd, fd]
            });
            let error;
            child.once('error', reason => { error = reason; });
            child.once('close', status => resolve({ status, error }));
        });
    } finally {
        fs.closeSync(fd);
    }
    return record(file, name, args, start, result, testNames).log;
}

function record(file, name, args, start, child, testNames) {
    const bytes = child.bytes ?? fs.readFileSync(file + '.log');
    const log = bytes.toString('utf8');
    const row = { name, args, elapsed: seconds(start), rc: child.status,
        sha256: sha(bytes) };
    try {
        if (child.error) throw child.error;
        if (testNames && child.status === 8 && fs.existsSync(file + '.xml')) {
            row.junit = sha(fs.readFileSync(file + '.xml'));
            row.selection = sha(fs.readFileSync(file + '.txt'));
        }
        if (child.status !== 0) throw new Error(name + ' exited ' + child.status);
        if (testNames) {
            const xml = fs.readFileSync(file + '.xml');
            row.junit = sha(xml);
            row.total = testNames.length;
            row.bad = [];
            row.slowest = reconcile(testNames, xml, log);
        }
        return { log, sha256: row.sha256 };
    } catch (error) {
        row.error = error.message;
        throw error;
    } finally {
        fs.writeFileSync(file + '.json', JSON.stringify(row, null, 2));
        console.log(name, row.elapsed, 's', row.error || 'OK');
    }
}

function inventory(json, applies = () => true, unitsOnly = false) {
    const { kind, version, tests } = json;
    check(kind === 'ctestInfo' && version.major === 1, 'Expected CTest JSON v1');
    const plan = new Map();
    for (const { name, properties, command } of tests) {
        if (!applies(name, properties)) continue;
        check(/^\S+$/.test(name) && !plan.has(name), 'Invalid or duplicate test ' + name);
        const { DISABLED, LABELS = [] } = Object.fromEntries(properties.map(p => [p.name, p.value]));
        const classes = LABELS.filter(label => ['unit', 'integration', 'checks', 'governance'].includes(label));
        check(classes.length === 1, 'Invalid execution class ' + name);
        const omitted = unitsOnly && classes[0] === 'integration';
        check(!DISABLED && (omitted || (command?.length && fs.statSync(command[0]).isFile())), 'Unavailable test ' + name);
        const group = classes[0] === 'governance' ? 'checks' : classes[0];
        check(!/^(unit|integration)\./.test(name) || name.startsWith(group + '.'), 'Incorrect class ' + name);
        plan.set(name, group);
    }
    check(plan.size, 'Empty CTest plan');
    return plan;
}

// Use the registered owner, including dedicated XT, AT and RunOS profiles.
function layer(id, group) {
    const { profiles, packages } = require('./owners.js');
    const target = profiles[id.slice(4)] || id.split('.')[1];
    if (packages.includes(target)) {
        check(group === 'unit', 'Public package requires unit tests: ' + id);
        return 'Common';
    }
    if (target === 'platform') check(group === 'integration', 'Expected platform integration');
    if (target === 'repository' || group === 'checks') return 'Checks';
    return group === 'unit' ? 'L1' : 'L2';
}

function select(graphs, scope) {
    check(['small', 'integration', 'full', 'common', 'l1', 'l2', 'checks'].includes(scope), 'Invalid scope');
    const selected = [];
    for (const [id, plan] of graphs) {
        for (const [name, group] of plan) {
            const kind = layer(id, group).toLowerCase();
            const include = scope === 'full' || (scope === 'small' && group !== 'integration') ||
                (scope === 'integration' && group !== 'unit') || kind === scope;
            if (include) selected.push({ id, name, group });
        }
    }
    check(selected.length, 'Empty selection');
    return selected;
}

module.exports = { layer, inventory, select, execute, executeBatch, readCases, reconcile, captureInventory, sha };
