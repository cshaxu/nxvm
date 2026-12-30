'use strict';

// Commit ancestry proves reachability only. A completed staged Large test
// and a verified push are both required before advancing the local record.
const fs = require('node:fs');
const path = require('node:path');
const { git, head, branch } = require('./handoff.js');
const { hash } = require('./publication.js');
const { createHash } = require('node:crypto');
const temp = require('./temp.js');
// Nested fixture repositories keep their acceptance indexes inside the lease.
const ledger = () => path.join(process.cwd().startsWith(temp.current + path.sep) ?
    process.cwd() : temp.archive, 'accepted');
const recordPath = (ref = branch()) => path.join(ledger(), createHash('sha256')
    .update(JSON.stringify([fs.realpathSync('.'), ref, git('remote', 'get-url', 'origin')]))
    .digest('hex') + '.json');
const read = file => JSON.parse(fs.readFileSync(file));
const empty = reason => ({ reason, baseline: null, reliable: false });

// Task ownership is independent of changed paths and the release owners.
function runosTask() {
    const file = 'docs/runos/states/CURRENT.md';
    if (!fs.existsSync(file)) return false;
    const packet = fs.readFileSync(file, 'utf8').split(/^## Active packet[ \t]*\r?$/m);
    // Retain the restriction on incomplete or ambiguous packets. T41 kept
    // the heading after closure and recorded inactivity in its first line.
    if (packet.length !== 2) return packet.length > 2;
    const body = packet[1].split(/^## /m, 1)[0].trim();
    return !/^No active RunOS task\.[^\r\n]*$/.test(body);
}

// Only a current, explicit owner grant can expand full integration coverage.
// It does not change RunOS ownership or the eligibility of earlier receipts.
function jointLarge() {
    const file = 'docs/nxvm/states/CURRENT.md';
    if (!fs.existsSync(file)) return false;
    const parts = fs.readFileSync(file, 'utf8').split(/^## Active packet[ \t]*\r?$/m);
    if (parts.length !== 2) return false;
    const body = parts[1].split(/^## /m, 1)[0].trim();
    return /^### M\d+ T\d+ S\d+ /u.test(body) &&
        /^\| Verification \| Owner-approved unrestricted Windows Large\. /m.test(body);
}

function selectBase(explicit, verifierKey) {
    if (explicit) return { baseline: explicit, reliable: true, explicit: true, reason: 'explicit task baseline' };
    try {
        const ref = branch();
        const file = recordPath(ref);
        if (!fs.existsSync(file)) return empty('no verified delivery for this checkout and branch');
        const index = read(file);
        if (index.version !== 1) return empty('unknown receipt version');
        const runos = runosTask();
        for (const record of index.records) {
            const file = temp.evidence(record.file);
            if (!/^[a-f0-9]{40}$/.test(record.head) || !fs.existsSync(file)) continue;
            const proof = read(file);
            if (hash(file) !== record.digest || proof.rc !== 0 || !['push', 'commit-push'].includes(proof.action) ||
                proof.entry !== 'delivery' || proof.state.phase !== 'tested' ||
                !(proof.state.acceptance?.depth === 'full' || (runos && proof.state.acceptance?.depth === 'runos')) ||
                proof.state.head !== record.head ||
                proof.state.pushed !== record.head || proof.state.ref !== ref) continue;
            if (verifierKey && proof.state.acceptance.results?.verifiers?.key !== verifierKey) continue;
            if (git('merge-base', record.head, 'HEAD') !== record.head) continue;
            const { test, results } = proof.state.acceptance;
            const selection = temp.evidence(path.resolve(path.dirname(record.file), '..', test, 'selection.json'));
            if (!results?.total || !fs.existsSync(selection) || hash(selection) !== results.selection) continue;
            if (verifierKey) return results.verifiers;
            return { baseline: record.head, reliable: true, reason: 'verified ' + file };
        }
        return empty('no accepted ancestor after history or receipt change');
    } catch {
        return empty('missing or unreadable acceptance history');
    }
}

function recordPush(file, receipt) {
    const state = receipt.state;
    if (receipt.rc !== 0 || !['push', 'commit-push'].includes(receipt.action) || state?.phase !== 'tested' ||
        !['full', 'runos'].includes(state.acceptance?.depth) || state.pushed !== head()) return;
    // Several Ps can share this qualification. Do not move past uncommitted
    // product changes, including deleted, staged and untracked inputs.
    const outstanding = git('status', '--porcelain=v1', '--no-renames', '--untracked-files=all', '-z')
        .split('\0').filter(Boolean).map(s => s.slice(3));
    if (outstanding.some(f => !f.startsWith('docs/'))) return;
    if (state.layers.length && (!state.baseProof.reliable || state.baseProof.explicit &&
        selectBase().baseline !== state.baseline)) return;
    const key = recordPath();
    fs.mkdirSync(ledger(), { recursive: true });
    let previous;
    try { previous = read(key); } catch { /* Replace unavailable cache with this complete proof. */ }
    if (previous?.version !== 1 || !Array.isArray(previous.records)) previous = { records: [] };
    const current = { head: state.pushed, file, digest: hash(file),
        baseline: state.baseline, coverage: state.acceptance, layers: state.layers };
    const data = { version: 1, records: [current, ...previous.records].slice(0, 32) };
    fs.writeFileSync(key + '.tmp', JSON.stringify(data), { flush: true });
    fs.renameSync(key + '.tmp', key);
    console.log('Accepted baseline', current.head);
}
// A publication proves only who wrote these bytes. It never advances
// acceptance or removes any source path from impact analysis.
function recordPublication(file, receipt) {
    if (receipt.action !== 'publish' || receipt.rc || receipt.state.phase !== 'publish') return;
    fs.mkdirSync(ledger(), { recursive: true });
    fs.writeFileSync(recordPath() + '.pending', JSON.stringify({ file, digest: hash(file) }));
}

function pendingOutputs(baseline, outputs) {
    try {
        const index = recordPath() + '.pending';
        if (!fs.existsSync(index)) return [];
        const { file: recorded, digest } = read(index);
        const file = temp.evidence(recorded);
        if (hash(file) !== digest) return [];
        const { action, rc, entry, state } = read(file);
        if (entry !== 'delivery' || rc !== 0 || action !== 'publish' || state.phase !== 'publish' ||
            state.head !== head() || state.ref !== branch() || state.baseline !== baseline ||
            !state.baseProof.reliable || !state.rows.length) return [];
        for (const row of state.rows)
            if (!outputs.includes(row.target) || hash(row.target) !== row.digest) return [];
        return state.rows.map(row => row.target);
    } catch (error) {
        console.warn('Pending publication unavailable:', error.message);
        return [];
    }
}

module.exports = { runosTask, jointLarge, selectBase, recordPush, recordPublication, pendingOutputs };
