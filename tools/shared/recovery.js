'use strict';

const { independent } = require('./owners.js');

// Recovery is scoped to a single staged publication. Never trust a failed
// suite as a pass. Reconcile completed leaf receipts with the current plan.
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const { createHash, randomUUID } = require('node:crypto');
const { hash } = require('./publication.js');
const { reconcile } = require('./coverage.js');
const digest = data => createHash('sha256').update(JSON.stringify(data)).digest('hex');

function stream(file) {
    const h = createHash('sha256');
    const buf = Buffer.allocUnsafe(1024 * 1024);
    const fd = fs.openSync(file, 'r');
    try {
        let n;
        while ((n = fs.readSync(fd, buf))) h.update(buf.subarray(0, n));
        return h.digest('hex');
    } finally {
        fs.closeSync(fd);
    }
}

function media(owner, once) {
    const source = require('./registrations').policies[owner]?.media || 'media-nxvm';
    const files = Array.isArray(source) ? [...source] : [];
    const root = files.length ? undefined : path.resolve('../nxvm-assets', source);
    if (root && fs.existsSync(root)) {
        for (const name of fs.readdirSync(root, { recursive: true })) {
            const file = path.join(root, name);
            if (fs.statSync(file).isFile()) files.push(file);
        }
    }
    return digest(files.sort().map(f => [f, fs.existsSync(f) ? once(f, () => stream(f)) : null]));
}

function proof(source, row, receipt, failed) {
    const base = path.join(source, row.task);
    try {
        const record = JSON.parse(fs.readFileSync(base + '.json'));
        if (record.name !== row.task || hash(base + '.json') !== receipt ||
            record.sha256 !== hash(base + '.log') || record.junit !== hash(base + '.xml')) return false;
        if (failed) {
            if (record.rc !== 8 || record.selection !== hash(base + '.txt') ||
                fs.readFileSync(base + '.txt', 'utf8') !== row.expected.join('\n') + '\n') return false;
        } else if (record.rc !== 0 || record.error) return false;
        reconcile(row.expected, fs.readFileSync(base + '.xml'), fs.readFileSync(base + '.log', 'utf8'), failed);
        return true;
    } catch {
        return false;
    }
}

function completed(source, row, key) {
    return proof(source, row, key.receipt);
}

// Rebuild the remaining selection from the original evidence on every
// continuation. The ledger names proof files but never supplies pass names.
function recoverCases(source, row, old, readTask) {
    const history = old.partial?.sources || [];
    const attempts = history.slice();
    const receipt = old.failed || old.partial?.retryReceipt;
    if (receipt) attempts.push({ run: path.basename(source), receipt });
    const sources = [];
    let retry = row.expected;
    for (const attempt of attempts) {
        const { run, receipt } = attempt;
        if (!/^run-[\w-]+$/.test(run) || !retry.length) return;
        const dir = path.join(path.dirname(source), run);
        const task = readTask(dir);
        const failed = task?.failed === receipt ? new Set() : undefined;
        if (!failed && task?.partial?.retryReceipt !== receipt) return;
        if (!proof(dir, { ...row, expected: retry }, receipt, failed)) return;
        const next = failed ? retry.filter(n => failed.has(n)) : [];
        if (next.length < retry.length) sources.push(attempt);
        retry = next;
    }
    if (sources.length) return { sources, passed: row.expected.filter(n => !retry.includes(n)), retry };
}

// Persist the input plan once. A torn final append cannot certify a batch.
// Replay supplies only receipt hashes, never pass names or acceptance status.
function restore(dir) {
    const file = path.join(dir, 'progress.json');
    if (fs.existsSync(file)) return JSON.parse(fs.readFileSync(file)).publication;
    const journal = path.join(dir, 'progress.jsonl');
    if (!fs.existsSync(journal)) return;
    const [plan, ...rows] = fs.readFileSync(journal, 'utf8').split('\n').slice(0, -1);
    if (!plan) return;
    const ledger = JSON.parse(plan);
    for (const line of rows) {
        const [task, receipt] = JSON.parse(line);
        const key = ledger.tasks[task];
        if (key.partial) key.partial.retryReceipt = receipt;
        else key.receipt = receipt;
    }
    saveLedger(dir, ledger);
    return ledger.publication;
}

function saveLedger(dir, ledger) {
    const file = path.join(dir, 'progress.json');
    const staging = file + '.' + randomUUID() + '.tmp';
    fs.writeFileSync(staging, JSON.stringify(ledger), { flag: 'wx' });
    fs.renameSync(staging, file);
    fs.unlinkSync(path.join(dir, 'progress.jsonl'));
}

function session(dir, source, publication, requests, registrations, jobs, tools, leaves = {}) {
    // The launcher changes its invocation ID for every command. Do not
    // expose it to workers or let it invalidate independent invocations.
    delete process.env.CODEX_TOOL_CALL_ID;
    // This run owns a new receipt directory. Keep the live lease intact for
    // temp.js, but compare its workspace root across continuations.
    const environment = { ...process.env };
    if (environment.NXVM_QUALIFICATION_DIR)
        environment.NXVM_QUALIFICATION_DIR = path.dirname(environment.NXVM_QUALIFICATION_DIR);
    const system = digest([os.hostname(), os.release(), os.arch(), process.execPath, jobs,
        Object.entries(environment).sort(), tools.map(file => [file, hash(file)])]);
    const ledger = { publication, system, tasks: {} };
    const prior = source && JSON.parse(fs.readFileSync(path.join(source, 'progress.json')));
    if (prior && prior.publication !== publication) throw Error('Different release for continuation');
    if (prior && prior.system !== system) throw Error('Continuation environment, tools or job count changed');
    const cache = new Map();
    const once = (file, load) => {
        if (!cache.has(file)) cache.set(file, load());
        return cache.get(file);
    };
    function identity(row) {
        const tests = row.expected.map(n => registrations.get(row.id).get(n));
        const binaries = new Set();
        for (const test of tests) {
            for (const arg of test.command) {
                const f = arg.replace(/^-D[\w.-]+(?::\w+)?=/, '');
                if (path.isAbsolute(f) && !/^(node|cmake|ctest)\.exe$/i.test(path.basename(f)) &&
                    /\.(exe|dll|sys|rom|ini|cmos|img|bin)$/i.test(f) && fs.existsSync(f))
                    binaries.add(f);
            }
        }
        const extra = row.group === 'integration' ? once(row.owner, () => media(row.owner, once)) : '';
        const audit = row.expected.includes('repository.automation') ?
            [...registrations].filter(([key]) => key.startsWith(row.id.split('.')[0] + '.'))
                .map(([key, cases]) => [key, [...cases]]) : null;
        const scripts = require('./handoff.js').testInputs(row, leaves);
        const files = [...binaries].map(f => [f, once(f, () => stream(f))]);
        return digest([row, tests, extra, scripts, files, audit]);
    }
    const histories = new Map([[source, prior]]);
    function matched(run, row, input) {
        if (!histories.has(run)) {
            try {
                histories.set(run, JSON.parse(fs.readFileSync(path.join(run, 'progress.json'))));
            } catch {
                histories.set(run, null);
            }
        }
        const ledger = histories.get(run);
        const task = ledger?.tasks?.[row.task];
        if (ledger?.publication === publication && ledger.system === system && task?.input === input)
            return task;
    }
    for (const row of requests) {
        const input = identity(row);
        const old = matched(source, row, input);
        const current = ledger.tasks[row.task] = { input };
        if (!old) continue;
        if ((old.failed || old.partial) && independent(row, registrations.get(row.id)))
            current.partial = recoverCases(source, row, old, run => matched(run, row, input));
        if (old.receipt && completed(source, row, old)) {
            current.from = path.basename(source);
            for (const suffix of ['.json', '.xml', '.txt', '.log'])
                fs.copyFileSync(path.join(source, row.task + suffix), path.join(dir, row.task + suffix),
                    fs.constants.COPYFILE_EXCL);
            current.receipt = old.receipt;
        }
    }
    const journal = path.join(dir, 'progress.jsonl');
    fs.writeFileSync(journal, JSON.stringify(ledger) + '\n', { flag: 'wx' });
    return {
        ledger,
        needs(row) {
            const key = ledger.tasks[row.task];
            return !key.from && key.partial?.retry.length !== 0;
        },
        retry(row) {
            const partial = ledger.tasks[row.task].partial;
            return partial ? { ...row, expected: partial.retry } : row;
        },
        failed(row) {
            const key = ledger.tasks[row.task];
            const file = path.join(dir, row.task + '.json');
            if (independent(row, registrations.get(row.id)) && fs.existsSync(file))
                key.failed = hash(file);
        },
        done(row) {
            const key = ledger.tasks[row.task];
            const receipt = hash(path.join(dir, row.task + '.json'));
            if (key.partial) {
                if (!proof(dir, { ...row, expected: key.partial.retry }, receipt))
                    throw Error('Incomplete retry: ' + row.task);
                key.partial.retryReceipt = receipt;
            } else key.receipt = receipt;
            fs.appendFileSync(journal, JSON.stringify([row.task, receipt]) + '\n');
        },
        save: () => saveLedger(dir, ledger)
    };
}

module.exports = { completed, restore, session };
