'use strict';

// Structured evidence joins the generated canonical records to native
// observations and checks cross-profile timing and provenance.
const fs = require('node:fs');
const fold = value => String(value ?? '').toLowerCase();
const readJson = file => JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
function requireValue(condition, message) {
    if (!condition) throw new Error(message);
}
function valueMap(records) {
    return new Map(records.map(record => [fold(record.key_id), record]));
}
function readExpected(catalog, profile) {
    const records = [];
    for (const line of fs.readFileSync(catalog, 'utf8').split(/\r?\n/).slice(1)) {
        if (!line.trim()) continue;
        const row = JSON.parse(line.trim().replace(/^\{/, '[').replace(/\},$/, ']'));
        const [key_id, recordProfile, level, source_rule, context] = row;
        if (fold(recordProfile) === fold(profile)) records.push({ key_id, profile: recordProfile, level, source_rule, context });
    }
    requireValue(records.length, `CPU timing result has unknown profile: ${profile}`);
    const expected = valueMap(records);
    requireValue(expected.size === records.length, `Duplicate catalog key for ${profile}`);
    return expected;
}
function keys(expected, results, profile) {
    requireValue(results.length === expected.size, `${profile} timing result count mismatch: actual=${results.length} expected=${expected.size}`);
    const seen = new Set();
    for (const result of results) {
        const key = fold(result.key_id);
        const canonical = expected.get(key);
        requireValue(canonical && !seen.has(key), `Unknown or duplicate timing key: ${result.key_id}`);
        for (const field of ['profile', 'level', 'source_rule', 'context']) {
            requireValue(fold(result[field]) === fold(canonical[field]), `Wrong ${field}: ${result.key_id}`);
        }
        requireValue(result.passed && !result.source_timing_unallocated, `Timing result is not conforming: ${result.key_id}`);
        seen.add(key);
    }
}
function readProfile(doc, profile) {
    requireValue(fold(doc.schema) === 'nxvm.cpu-timing-results.v1' && fold(doc.profile) === fold(profile),
        `${profile} timing result document has an invalid schema or profile`);
    requireValue(Array.isArray(doc.results), `Missing ${profile} results array`);
    return doc.results;
}

function verifyCpuResults(results, profile, generic) {
    const present = ['key_id', 'profile', 'level', 'source_rule', 'context', 'ticks', 'formula_inputs',
        'form_id', 'retirement_origin', 'source_timing_unallocated', 'passed'];
    for (const result of results) {
        const key = result.key_id;
        for (const field of present) {
            requireValue(Object.hasOwn(result, field) && (generic || result[field] != null),
                `CPU timing result has no ${field} for key ${key}`);
        }
        const domain = fold(result.timing_domain ?? 'cpu');
        if (generic) {
            requireValue(domain === 'cpu' || domain === 'mcp', `Unknown timing domain: ${key}`);
            if (domain === 'mcp') {
                requireValue(fold(key) === 'i386-esc' && result.ticks === null &&
                    fold(result.handoff_kind) === 'cpu_fpu_command' && result.coprocessor_profile === '80387' &&
                    result.escape_opcode === 216 && result.escape_modrm === 192 &&
                    result.coprocessor_remaining_ticks > 0 && result.coprocessor_remaining_ticks <= 19,
                    `CPU timing MCP result is not conforming: ${key}`);
                continue;
            }
        }
        requireValue((!generic || fold(key) !== 'i386-esc') && result.ticks >= 0 &&
            fold(result.form_id).trim() && fold(result.retirement_origin).trim(), `Timing result is not conforming: ${key}`);
        if (generic) continue;
        const axis = profile === '80286' ? result.context : key;
        let bits = 0;
        if ((profile === '80286' ? /LOCK/i : /-LOCK(?:-|$)/i).test(axis)) bits |= 32;
        if ((profile === '80286' ? /SEGMENT/i : /-SEGMENT(?:-|$)/i).test(axis)) bits |= 128;
        if (profile === '80286' && /EA-BID/i.test(axis)) bits |= 64;
        if (profile === '80286' && /NEXT-BYTE/i.test(axis)) bits |= 2;
        if ((profile === '80286' ? /ODD-WORD/i : /-ODD-WORD(?:-|$)/i).test(axis) && (profile === '8086' || !/REP-PHASE-ZERO/i.test(axis))) bits |= 256;
        if (profile === '80286' ? /REP-PHASE/i.test(axis) : /^I(?:86|186)-REP-/i.test(key)) bits |= 4 | 512;
        requireValue((result.formula_inputs & bits) === bits, `Timing result is missing required formula inputs: ${key}`);
    }
}

function verify8088(document, results) {
    const baseRows = readProfile(document, '8086');
    requireValue(baseRows.length === results.length, '8088/8086 result corpus count mismatch');
    const base = valueMap(baseRows);
    const peers = new Map();
    for (const [key, result] of base) {
        if (!/-odd-word(?:-|$)/.test(key)) continue;
        const normal = key.replaceAll('-odd-word', '');
        if (!peers.has(normal)) peers.set(normal, []);
        peers.get(normal).push(result);
    }
    // The manual's T column covers forms without a separately exercised odd peer.
    const transfers = {90:1,91:1,92:2,93:2,94:4,97:1,99:2,101:1,102:1,103:2,104:2,
        105:1,106:2,108:1,109:2,112:1,113:1,119:5,121:5,122:5,123:3,133:1};
    const oddTransfers = {92:1,94:2,97:1,99:2,106:1,109:1};
    for (const result of results) {
        const key = fold(result.key_id);
        const baseKey = 'i86-' + key.slice(4);
        const baseResult = base.get(baseKey);
        requireValue(baseResult && Number(result.retirement_origin) !== 11, `8088 result has no valid 8086 peer: ${key}`);
        const normal = baseKey.replaceAll('-odd-word', '');
        let ticks = Number(baseResult.ticks);
        if (/^i86-into-not/.test(baseKey)) {
            // Only the taken interrupt path contributes Table 2-21's transfers.
        } else if (/^i86-esc-m/.test(baseKey)) {
            requireValue(base.has(normal), `8088 manual base is missing: ${baseKey}`);
            ticks = Number(base.get(normal).ticks) + 4;
        } else if (Object.hasOwn(transfers, result.form_id)) {
            const odd = (result.formula_inputs & 256) ? oddTransfers[result.form_id] || 0 : 0;
            ticks += 4 * (transfers[result.form_id] - odd);
        } else {
            const matches = (peers.get(normal) || [])
                .filter(peer => String(peer.form_id) === String(result.form_id)).map(peer => Number(peer.ticks));
            requireValue(new Set(matches).size <= 1, `8086 odd-word peer is ambiguous: ${baseKey}`);
            if (matches.length) ticks = matches[0];
        }
        requireValue(Number(result.ticks) === ticks,
            `8088 Table 2-21 transfer mismatch: ${result.key_id} actual=${result.ticks} expected=${ticks}`);
    }
}

function verify(mode, catalog, doc, base) {
    const generic = mode === 'all';
    let results;
    let profile = mode;
    if (generic) {
        results = doc.results ?? [doc].flat();
        profile = doc.profile ?? results[0]?.profile;
    } else results = readProfile(doc, profile);
    const expected = readExpected(catalog, profile);
    const count = { '8086': 1053, '8088': 1053, '80186': 616 }[mode];
    if (count) requireValue(expected.size === count, `${profile} canonical-key count mismatch: ${expected.size}`);
    keys(expected, results, profile);
    if (mode === '8088') verify8088(base, results);
    else verifyCpuResults(results, profile, generic);
    const heading = generic ? 'CPU timing' : `${profile} timing`;
    console.log(`${heading} results verified: ${mode === '8088' ? 'Table-2-21-keys' : 'conforming_keys'}=${results.length}`);
}

if (require.main === module) try {
    const [mode, catalog, file, base, ...extra] = process.argv.slice(2);
    requireValue(['8086', '8088', '80186', '80286', 'all'].includes(mode) && catalog && file && !extra.length &&
        Boolean(base) === (mode === '8088'), 'Usage: node verify_cpu_timing_results.js <8086|8088|80186|80286|all> <catalog.inc> <results.json> [8086-results.json]');
    verify(mode, catalog, readJson(file), base && readJson(base));
} catch (error) {
    console.error(error.message);
    process.exitCode = 1;
}

module.exports = { readExpected, readJson, verify };
