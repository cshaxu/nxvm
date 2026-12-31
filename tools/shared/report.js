'use strict';

// Measure actual scheduler intervals. Concurrent batches contribute only
// once to active time. Reused receipts have no new execution interval.
const fs = require('node:fs');
const path = require('node:path');
const { layer } = require('./coverage.js');

function times(rows) {
    const spans = rows.filter(r => r.end !== undefined).sort((a, b) => a.start - b.start);
    let end = 0, active = 0, sum = 0;
    for (const span of spans) {
        sum += span.end - span.start;
        active += Math.max(0, span.end - Math.max(end, span.start));
        end = Math.max(end, span.end);
    }
    const seconds = ms => Math.round(ms) / 1000;
    return { activeSeconds: seconds(active), batchSeconds: seconds(sum),
        spanSeconds: seconds(spans.length ? end - spans[0].start : 0) };
}

function report(dir, requests, widths, proven) {
    const groups = new Map();
    function register(key, task, cases, covers) {
        if (!groups.has(key)) groups.set(key, []);
        const row = { task, cases, covers, status: 'pending' };
        groups.get(key).push(row);
        return [task, row];
    }
    const tasks = new Map(requests.map(r => register(layer(r.id, r.group), r.task,
        r.expected.length, r.covers.length)));
    for (const width of widths) {
        const task = width + '-audit';
        tasks.set(...register('gates', task, 0, 0));
    }
    for (const { id, name, task, source } of proven) {
        const [, proof] = register(layer(id, 'unit'), task, 1, 0);
        Object.assign(proof, { name, status: 'reused', from: path.basename(source) });
    }
    async function measure(task, run) {
        const row = tasks.get(task);
        row.start = performance.now();
        try {
            await run();
            row.status = 'passed';
        } catch (error) {
            row.status = 'failed';
            throw error;
        } finally {
            row.end = performance.now();
        }
    }
    function save(session) {
        for (const row of tasks.values()) {
            const proof = session?.ledger.tasks[row.task];
            if (proof?.from || proof?.partial?.retry.length === 0) row.status = 'reused';
            if (proof?.partial) row.retained = proof.partial.passed.length;
            if (proof?.from) row.from = proof.from;
        }
        const totals = {};
        for (const [key, rows] of groups) {
            const selected = rows.reduce((n, r) => n + r.cases + r.covers, 0);
            const accepted = rows.filter(r => ['passed', 'reused'].includes(r.status));
            const passed = accepted.reduce((n, r) => n + r.cases + r.covers, 0);
            const status = rows.some(r => r.status === 'failed') ? 'failed' :
                accepted.length === rows.length ? 'passed' : 'incomplete';
            const summary = { status, selected, passed, ...times(rows) };
            totals[key] = summary;
            fs.writeFileSync(path.join(dir, key + '.json'), JSON.stringify({ ...summary, batches: rows }, null, 2));
            console.log(key, status, passed + '/' + selected, summary.activeSeconds, 's active');
        }
        fs.writeFileSync(path.join(dir, 'layers.json'), JSON.stringify(totals, null, 2));
    }
    return { measure, save };
}

module.exports = { report, times };
