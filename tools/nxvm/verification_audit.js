'use strict';

// No CTest execution or reuse. Review mode also runs governance checks.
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
    // CTest 4.4 omits the zero-failure clause. Still require all names and JUnit counts.
    const summaries = [...log.matchAll(/^100% tests passed(?:, 0 tests failed)? out of (\d+)\s*$/gm)];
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

function readStep(dir, name, prefix, { requireMarkers = false, includeXml = false } = {}) {
    const base = path.join(dir, prefix + name);
    const log = fs.readFileSync(base + '.log');
    const xml = name.endsWith('-build') ? null : fs.readFileSync(base + '.xml');
    const hashes = { log: sha(log) };
    const output = log.toString('utf8');
    // Negative ownership checks intentionally emit nested CMake diagnostics.
    check(!/^(FAILED:|ninja: build stopped)/m.test(output), 'Ninja failure in log');
    if (requireMarkers && /^(x64|x86)-build$/.test(name)) {
        check(output.includes('Strict CPU smoke command audit passed: 44 target-local compile commands.'),
            'missing Strict CPU marker');
        check(/Direct-compilation matrix passed: [1-9]\d* rows, \d+ retained strict, \d+ deferred\./.test(output),
            'missing Direct-compilation marker');
        check(/Verified [1-9]\d* code and script files, 29 scalar probes/.test(output),
            'missing scalar probe marker');
    }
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
    return { name, elapsed, hashes, covered, command, cases, xml: includeXml ? xml : undefined,
        tree: output.match(/^Test project (.+)$/m)?.[1] };
}

function audit(dir, names, prefix = '', requireMarkers = false) {
    const results = [];
    for (const name of names) {
        try {
            const { cases, tree, ...step } = readStep(dir, name, prefix, { requireMarkers });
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

// Read the direct, single-line registrations emitted for the four packages.
// CTest discovery can write into the build tree, so never invoke it here.
function registrations(directory) {
    const file = path.join(directory, 'CTestTestfile.cmake');
    const result = new Map();
    for (const line of fs.readFileSync(file, 'utf8').split(/\r?\n/)) {
        if (!/^(add_test|set_tests_properties)\(/.test(line)) continue;
        const match = line.match(/^(\w+)\((?:\[=\[([^\]]+)\]=\]|"([^"]+)") (.*)\)$/);
        check(match, 'unsupported registration in ' + file);
        const name = match[2] || match[3];
        if (match[1] === 'add_test') {
            const cmd = match[4].match(/^"([^"]+)"(.*)$/);
            check(cmd && path.isAbsolute(cmd[1]) && !result.has(name), 'invalid command ' + name);
            result.set(name, { exe: cmd[1], args: cmd[2] });
        } else {
            const row = result.get(name);
            check(row && !row.properties, 'invalid properties ' + name);
            const props = match[4].split(' _BACKTRACE_TRIPLES ')[0];
            const cwd = props.match(/ WORKING_DIRECTORY "([^"]+)"/);
            row.cwd = path.resolve(directory, cwd ? cwd[1] : '.');
            row.properties = cwd ? props.replace(cwd[0], '') : props;
        }
    }
    for (const [name, row] of result) check(row.properties, 'missing properties ' + name);
    return result;
}

function underBuild(directory) {
    const resolved = fs.realpathSync(directory);
    const relative = path.relative(path.resolve(__dirname, '../../build'), resolved);
    check(relative && !relative.startsWith('..') && !path.isAbsolute(relative),
        'expected current repository build input');
    return resolved;
}

function overlap(dir, countWork = false) {
    const groups = {};
    const rows = [];
    const scripts = new Map();
    const aggregates = new Map();
    const executables = new Map();
    const native = { files: 0, bytes: 0, hashed: 0, bytesHashed: 0 };
    function recordScript(row, id, suite, seconds) {
        const key = sha(JSON.stringify([id, row.exe, row.args, row.properties]));
        if (!scripts.has(key)) scripts.set(key, { id, commandAndProperties: key,
            args: countWork ? row.args : undefined, observations: [] });
        scripts.get(key).observations.push({ suite, seconds });
    }
    function executable(exe) {
        if (!executables.has(exe)) {
            const file = underBuild(exe);
            const stat = fs.statSync(file);
            check(stat.isFile() && stat.size > 0, 'invalid executable ' + exe);
            executables.set(exe, { file, size: stat.size });
            native.files++;
            native.bytes += stat.size;
        }
        return executables.get(exe);
    }
    function fingerprint(entry) {
        if (!entry.hash) {
            const data = fs.readFileSync(entry.file);
            check(data.length === entry.size, 'executable changed during scan');
            entry.hash = sha(data);
            native.hashed++;
            native.bytesHashed += data.length;
        }
        return entry.hash;
    }
    for (const name of [...units, 'x64-integration', ...standalone]) {
        const step = readStep(dir, name, '');
        const width = name.slice(0, 3);
        check(step.tree && path.isAbsolute(step.tree), 'missing CTest project ' + name);
        const tree = underBuild(step.tree);
        if (!standalone.includes(name)) {
            if (!aggregates.has(width)) aggregates.set(width, { tree, cases: new Map() });
            const combined = aggregates.get(width);
            check(combined.tree === tree, 'mixed aggregate trees ' + width);
            for (const [id, time] of step.cases) {
                check(!combined.cases.has(id), 'ambiguous aggregate case ' + id);
                combined.cases.set(id, { time, suite: name });
            }
            continue;
        }
        const pkg = name.slice(4);
        const aggregate = aggregates.get(width);
        check(tree !== aggregate.tree, 'standalone tree equals aggregate tree ' + name);
        const independent = registrations(tree);
        const received = registrations(underBuild(path.join(aggregate.tree, 'test', pkg)));
        check(independent.size === step.cases.size, 'standalone inventory changed ' + name);
        for (const [id, seconds] of step.cases) {
            const a = independent.get(id), b = received.get(id);
            const other = aggregate.cases.get(id);
            check(a && b && other, 'missing paired case ' + name + '/' + id);
            const sameDirectory = a.cwd === b.cwd;
            const sameProperties = a.properties === b.properties;
            const sameArguments = a.args === b.args;
            const sameCommand = sameArguments && a.exe === b.exe;
            const cmake = exe => /^cmake(?:\.exe)?$/i.test(path.basename(exe));
            check(cmake(a.exe) === cmake(b.exe), 'launcher mismatch ' + id);
            if (cmake(a.exe)) {
                recordScript(a, id, name, seconds);
                recordScript(b, id, other.suite, other.time);
            } else if (countWork) continue;
            let group;
            if (!sameProperties) group = 'properties-differ';
            else if (!cmake(a.exe)) {
                const left = executable(a.exe), right = executable(b.exe);
                const same = left.size === right.size && fingerprint(left) === fingerprint(right);
                group = same ? 'native-same' : 'native-different';
            } else if (!sameArguments) group = 'script-arguments-differ';
            else if (!sameCommand) group = 'script-launcher-differs';
            else group = sameDirectory ? 'same-script-and-cwd' : 'same-script-other-cwd';
            const totals = groups[group] ??= { pairs: 0, standaloneSeconds: 0, aggregateSeconds: 0 };
            totals.pairs++;
            totals.standaloneSeconds += seconds;
            totals.aggregateSeconds += other.time;
            rows.push({ width, id, suite: other.suite, group, sameCommand, sameArguments,
                sameProperties, sameDirectory, standaloneSeconds: seconds, aggregateSeconds: other.time });
        }
    }
    for (const totals of Object.values(groups)) {
        totals.standaloneSeconds = Number(totals.standaloneSeconds.toFixed(3));
        totals.aggregateSeconds = Number(totals.aggregateSeconds.toFixed(3));
    }
    const repeatedScripts = [...scripts.values()].filter(s => s.observations.length > 1);
    if (countWork) {
        const inventory = require('./verification_work.js');
        console.log(JSON.stringify(inventory(repeatedScripts), null, 2));
        return;
    }
    console.log(JSON.stringify({ diagnosticOnly: true, pairs: rows.length, groups, native,
        repeatedScripts, rows }, null, 2));
}

function main(args) {
    const [mode, before, after, packages] = args;
    if (mode === 'matrix' && (args.length === 2 || args.length === 3)) {
        const steps = [...standalone.flatMap(name => [name + '-build', name]), ...full];
        const runs = args.slice(1).map(dir => audit(dir, steps, '', true));
        for (const run of runs) {
            const totals = { standalone: 0, builds: 0, units: 0, integration: 0 };
            for (const step of run.results) {
                const bucket = !full.includes(step.name) ? 'standalone' :
                    step.name.endsWith('-build') ? 'builds' : step.name.endsWith('-unit') ? 'units' : 'integration';
                totals[bucket] += step.elapsed;
            }
            run.seconds = totals;
        }
        return summarize(runs);
    }
    if (mode === 'review' && args.length === 3)
        return require('./verification_review.js')(underBuild(before), after, readStep);
    if (mode === 'overlap' && args.length === 2) return overlap(before);
    if (mode === 'work' && args.length === 2) return overlap(before, true);
    check(['full', 'units'].includes(mode) && after && args.length <= 4 &&
        (!packages || mode === 'full'),
        'usage: node tools/nxvm/verification_audit.js full|units BEFORE AFTER [STANDALONE] or overlap|work DIR or review DIR EVIDENCE or matrix DIR [AFTER]');
    const runs = [before, after].map(dir => {
        const prefix = path.basename(path.resolve(dir)) + '-';
        const steps = mode === 'units' ? units : full;
        const prefixed = fs.existsSync(path.join(dir, prefix + steps[0] + '.log'));
        check(!(prefixed && fs.existsSync(path.join(dir, steps[0] + '.log'))),
            'mixed run prefixes in ' + dir);
        return audit(dir, steps, prefixed ? prefix : '');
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
    summarize(runs);
}

function summarize(runs) {
    const changes = (runs[1]?.results || []).map((step, i) => {
        const previous = new Set(runs[0].results[i].names);
        const current = new Set(step.names);
        return { name: step.name,
            secondsDelta: Number((step.elapsed - runs[0].results[i].elapsed).toFixed(3)),
            added: step.names.filter(n => !previous.has(n)),
            removed: [...previous].filter(n => !current.has(n)) };
    });
    for (const run of runs) {
        for (const step of run.results) {
            step.namesSha256 = sha(JSON.stringify(step.names));
            delete step.names;
        }
    }
    console.log(JSON.stringify({ diagnosticOnly: true, runs, changes }, null, 2));
}

module.exports = { readCases, readStep, registrations, underBuild };
if (require.main === module) {
    try {
        main(process.argv.slice(2));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
