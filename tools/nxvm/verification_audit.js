'use strict';

// Read completed CTest receipts only. Never runs a gate or authorizes reuse.
const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');

const sha = data => createHash('sha256').update(data).digest('hex');
const units = ['x64-unit', 'x86-unit'];
const full = ['x64-build', 'x86-build', ...units, 'x64-integration'];
const standalone = ['x64', 'x86'].flatMap(width =>
    ['x86-core-base', 'x86-core-soft', 'x86-core-whp', 'x86-nxvm']
        .filter(pkg => width === 'x64' || pkg !== 'x86-core-whp')
        .map(pkg => width + '-' + pkg));

function check(condition, message) {
    if (!condition) throw new Error(message);
}

// Limited to the project's CTest JUnit dialect. Ignore escaped program output.
function readCases(xml, log) {
    const text = xml.toString('utf8');
    const header = text.match(/^\s*(?:<\?xml[^>]*>\s*)?<testsuite\s[^>]*>/)?.[0];
    check(header && /<\/testsuite>\s*$/.test(text), 'incomplete CTest suite');
    for (const field of ['failures', 'disabled', 'skipped']) {
        check(header.split(/\s+/).includes(field + '="0"'), 'nonzero or missing ' + field);
    }
    const total = Number(header.match(/\btests="(\d+)"/)?.[1]);
    check(total > 0 && !/<(?:failure|skipped|error)\b/.test(text), 'empty or failed suite');
    const summaries = [...log.matchAll(/^100% tests passed, 0 tests failed out of (\d+)\s*$/gm)];
    check(summaries.length === 1 && Number(summaries[0][1]) === total, 'log count mismatch');
    const times = new Map();
    for (const [tag] of text.matchAll(/<testcase\s[^>]*>/g)) {
        const name = tag.match(/\sname="([^"]+)"/)?.[1];
        const seconds = Number(tag.match(/\stime="([\d.eE+-]+)"/)?.[1]);
        check(name && !times.has(name) && /\sstatus="run"/.test(tag) &&
            Number.isFinite(seconds) && seconds >= 0, 'duplicate or invalid case ' + name);
        times.set(name, seconds);
    }
    check(times.size === total && text.split('</testcase>').length === total + 1,
        'incomplete case list');
    const passed = [...log.matchAll(/^\s*\d+\/\d+ Test\s+#\d+: (\S+)\s+\.*\s+Passed\s+[\d.]+ sec\s*$/gm)]
        .map(match => match[1]);
    check(passed.length === total && new Set(passed).size === total &&
        passed.every(name => times.has(name)), 'log and XML case names disagree');
    return times;
}

function readStep(dir, name, prefix) {
    const base = path.join(dir, prefix + name);
    const log = fs.readFileSync(base + '.log');
    const xml = name.endsWith('-build') ? null : fs.readFileSync(base + '.xml');
    const hashes = { log: sha(log) };
    const output = log.toString('utf8');
    // Negative ownership checks intentionally emit nested CMake diagnostics.
    check(!/^(FAILED:|ninja: build stopped)/m.test(output), 'Ninja failure in log');
    const cases = xml ? readCases(xml, output) : new Map();
    if (xml) hashes.xml = sha(xml);
    const json = fs.existsSync(base + '.json');
    const compact = fs.existsSync(base + '.receipt');
    check(json !== compact, 'expected exactly one receipt');
    let elapsed, covered, command;
    if (json) {
        const row = JSON.parse(fs.readFileSync(base + '.json', 'utf8'));
        check(row.name === name && row.rc === 0 && row.sha256 === hashes.log,
            'step, return code or log digest mismatch');
        if (xml) check(row.junit === hashes.xml && row.total === cases.size &&
            Array.isArray(row.bad) && !row.bad.length, 'JUnit receipt mismatch');
        check(Array.isArray(row.args) && row.args.length > 0, 'missing command');
        command = row.args;
        elapsed = row.elapsed;
        covered = Object.keys(hashes);
    } else {
        const line = fs.readFileSync(base + '.receipt', 'utf8').split(/\r?\n/, 1)[0];
        const match = line.match(/^(\d+(?:\.\d+)?) ([a-fA-F0-9]{64})$/);
        check(match, 'invalid compact receipt');
        elapsed = Number(match[1]);
        covered = Object.keys(hashes).filter(key => hashes[key] === match[2].toLowerCase());
        check(covered.length === 1, 'compact receipt digest mismatch');
        command = null;
    }
    check(Number.isFinite(elapsed) && elapsed >= 0, 'invalid elapsed seconds');
    return { name, elapsed, hashes, covered, command, cases };
}

function audit(dir, names, prefix = '') {
    const results = [];
    for (const name of names) {
        try {
            const { cases, ...step } = readStep(dir, name, prefix);
            const sorted = [...cases.keys()].sort();
            results.push({ ...step, count: cases.size, names: sorted,
                slowest: [...cases].sort((a, b) => b[1] - a[1]).slice(0, 3) });
        } catch (error) {
            throw new Error(path.join(dir, prefix + name) + ': ' + error.message);
        }
    }
    return { dir, sumSeconds: Number(results.reduce((sum, r) => sum + r.elapsed, 0).toFixed(3)),
        results };
}

function main(args) {
    const [mode, before, after, packages] = args;
    check(['full', 'units'].includes(mode) && after && args.length <= 4 &&
        (!packages || mode === 'full'),
        'usage: node tools/nxvm/verification_audit.js full|units BEFORE AFTER [STANDALONE]');
    const runs = [before, after].map(dir => {
        const prefix = path.basename(path.resolve(dir)) + '-';
        const steps = mode === 'units' ? units : full;
        const prefixed = fs.existsSync(path.join(dir, prefix + steps[0] + '.log'));
        check(!(prefixed && fs.existsSync(path.join(dir, steps[0] + '.log'))),
            'mixed run prefixes in ' + dir);
        return audit(dir, steps, prefixed ? prefix : '');
    });
    const changes = runs[1].results.map((step, i) => {
        const previous = new Set(runs[0].results[i].names);
        const current = new Set(step.names);
        return { name: step.name,
            secondsDelta: Number((step.elapsed - runs[0].results[i].elapsed).toFixed(3)),
            added: step.names.filter(n => !previous.has(n)),
            removed: [...previous].filter(n => !current.has(n)) };
    });
    if (packages) {
        const independent = audit(packages, standalone);
        for (const step of independent.results) {
            const aggregate = new Set(runs[1].results
                .filter(r => r.name.startsWith(step.name.slice(0, 4))).flatMap(r => r.names));
            step.onlyStandalone = step.names.filter(n => !aggregate.has(n));
        }
        runs.push(independent);
    }
    for (const run of runs) {
        for (const step of run.results) {
            step.namesSha256 = sha(JSON.stringify(step.names));
            delete step.names;
        }
    }
    console.log(JSON.stringify({ diagnosticOnly: true, runs, changes }, null, 2));
}

try {
    main(process.argv.slice(2));
} catch (error) {
    console.error(error.message);
    process.exitCode = 1;
}
