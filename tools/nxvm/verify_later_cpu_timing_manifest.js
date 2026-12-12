'use strict';
// Manifest selectors contain negative lookahead, unsupported by CMake's regex engine.
const fs = require('node:fs');
const path = require('node:path');
const args = process.argv.slice(2);
const partition = args[0] === '--partition';
if (partition) args.shift();
const [profile, provided, ...extra] = args;
const files = {
    '8086': 't435-s2-8086-timing-manifest.json',
    '80186': 't435-s2-80186-timing-manifest.json',
    '80286': 't435-s2-80286-timing-manifest.json',
    '80386DX': 't435-s2-80386-timing-manifest.json'
};
const required = ['id', 'level', 'source_rule', 'route', 'status', 'batch', 'test'];
function fail(message) { throw new Error(message); }
try {
    if (!Object.hasOwn(files, profile) || extra.length || (partition && !['80286', '80386DX'].includes(profile))) {
        fail('Usage: node verify_later_cpu_timing_manifest.js [--partition] <8086|80186|80286|80386DX> [manifest]');
    }
    const file = provided || path.join('docs/nxvm/etc/cpu-timing', files[profile]);
    const manifest = JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
    if (manifest.schema !== 'nxvm.cpu-timing-manifest.v1' || manifest.profile !== profile) fail('Unexpected manifest schema or profile');
    const expand = item => {
        let keys = [String(item.id)];
        for (const [axis, values] of Object.entries(item)) {
            if (required.includes(axis) || ['overrides', 'base_selector', 'id_suffix'].includes(axis) || !Array.isArray(values)) continue;
            keys = keys.flatMap(key => values.map(value => key.split(`{${axis}}`).join(String(value))));
        }
        return keys;
    };
    if (partition) verifyPartition(manifest, expand);
    else verifyManifest(manifest, expand);
} catch (error) {
    console.error(error.message);
    process.exitCode = 1;
}

function verifyManifest(manifest, expand) {
    const contextsRequired = ['id_suffix','base_selector','source_rule','route','status','batch','test'];
    function requireFields(item, fields) {
        for (const field of fields) {
            if (item[field] == null || String(item[field]).trim() === '') fail(`Missing ${field}`);
        }
    }
    const seen = new Map();
    const counts = {L3:0,L2:0,conforming:0,'wrong-value':0,unallocated:0,'missing-input':0,'missing-test':0};
    const levels = {
        '8086': ['L3', 'L2:G3'],
        '80186': ['L3', 'L2:midpoint'],
        '80286': ['L3'],
        '80386DX': ['L3', 'L2']
    };
    const legacyOverrides = profile === '8086' || profile === '80186';
    const validStatus = status => typeof status === 'string' &&
        manifest.status_values.some(value => value.toLowerCase() === status.toLowerCase());
    for (const item of manifest.base_templates) {
        requireFields(item, required);
        if (!levels[profile].includes(item.level)) fail(`Unsupported tier ${item.level}`);
        for (const key of expand(item)) {
            const canonical = key.toLowerCase();
            if (seen.has(canonical)) fail(`Duplicate key ${key}`);
            const override = legacyOverrides && Object.entries(item.overrides || {})
                .find(([name]) => name.toLowerCase() === canonical);
            const status = (override ? override[1] ?? item.status : item.status).toLowerCase();
            if (!Object.hasOwn(counts, status) || !validStatus(status)) fail(`Unknown status ${status}`);
            seen.set(canonical, { key, tier: item.level === 'L3' ? 'L3' : 'L2' });
            counts[seen.get(canonical).tier]++;
            counts[status]++;
        }
    }
    if (seen.size !== manifest.expected.base || counts.L3 !== manifest.expected.L3 || counts.L2 !== manifest.expected.L2) fail('Base count mismatch');
    function contextKeys(sets, axes, combination = false) {
        const result = new Set();
        const totals = { total: 0, L3: 0, L2: 0, unallocated: 0, 'missing-input': 0, 'missing-test': 0 };
        for (const item of sets || []) {
            let fields = contextsRequired;
            if (profile === '8086') {
                fields = combination ? ['id_suffix', 'base_selector', 'count'] :
                    contextsRequired.filter(field => field !== 'status');
            }
            requireFields(item, fields);
            let suffixes = [item.id_suffix];
            for (const axis of axes) {
                if (item[axis] != null) suffixes = item[axis].map(value => item.id_suffix.split(`{${axis}}`).join(String(value)));
            }
            const selector = new RegExp(item.base_selector);
            let setCount = 0;
            for (const { key: base, tier } of seen.values()) {
                const matchAll = profile === '8086' && !combination && item.base_selector === 'all';
                if (!matchAll && !selector.test(base)) continue;
                for (const suffix of suffixes) {
                    const key = `${base}-${suffix}`.toLowerCase();
                    if (result.has(key)) fail(`Duplicate context ${key}`);
                    result.add(key);
                    if (profile === '8086') {
                        const stringForm = /^I86-(STRING|REP)-/.test(base);
                        const status = matchAll && stringForm ? item.string_status :
                            item.status ?? (combination && stringForm ? item.string_status : item.default_status);
                        if (!validStatus(status)) fail(`Unknown context status ${status} for ${key}`);
                        const bucket = status.toLowerCase();
                        if (Object.hasOwn(totals, bucket)) totals[bucket]++;
                        totals[tier]++;
                    }
                    setCount++;
                }
            }
            if (profile === '8086' && combination && setCount !== Number(item.count)) {
                fail(`Combination count mismatch for ${item.id_suffix}`);
            }
        }
        totals.total = result.size;
        return { keys: result, totals };
    }
    const axes = profile === '80286' ? ['phase', 'bytes'] : ['phase'];
    const contexts = contextKeys(manifest.context_key_sets,
        profile === '80386DX' ? ['phase', 'kind'] : profile === '8086' ? [] : axes);
    const combinations = contextKeys(profile === '80386DX' ? [] : manifest.combination_context_sets, axes, true);
    const expected = manifest.expected;
    if (contexts.keys.size !== expected.contexts || combinations.keys.size !== expected.combinations) fail('Context count mismatch');

    const baseSummary = `${profile} timing manifest: base=${seen.size} L3=${counts.L3}${profile !== '80286' ? ` L2=${counts.L2}` : ''} conforming=${counts.conforming} wrong=${counts['wrong-value']} unallocated=${counts.unallocated} missing_input=${counts['missing-input']} missing_test=${counts['missing-test']}`;
    if (profile === '8086') {
        for (const item of manifest.context_templates || []) requireFields(item, [...required, 'base']);
        requireFields(manifest.combination_defaults || {}, ['level', 'source_rule', 'route', 'batch', 'test']);
        const c = contexts.totals;
        const m = combinations.totals;
        if (c.L3 !== expected.context_L3 || c.L2 !== expected.context_L2 ||
            m.L3 !== expected.combination_L3 || m.L2 !== expected.combination_L2) fail('Context or combination tier mismatch');
        console.log(baseSummary);
        console.log(`8086 timing contexts: total=${c.total} L3=${c.L3} L2=${c.L2} unallocated=${c.unallocated} missing_input=${c['missing-input']}`);
        console.log(`8086 timing combinations: total=${m.total} L3=${m.L3} L2=${m.L2} unallocated=${m.unallocated} missing_input=${m['missing-input']} missing_test=${m['missing-test']}`);
    } else {
        for (const key of combinations.keys) if (contexts.keys.has(key)) fail(`Combination duplicates context ${key}`);
        console.log(`${baseSummary} contexts=${contexts.keys.size}${profile !== '80386DX' ? ` combinations=${combinations.keys.size}` : ''}`);
    }
}

function verifyPartition(manifest, expand) {
    const is286 = manifest.profile === '80286';
    function owner(key) {
        if (is286) {
            if (/^I286-(STRING|REP)-/i.test(key)) return 'S4';
            if (/^I286-(JCC|JCXZ|LOOP|LOOPE|LOOPNE|INTO)-/i.test(key)) return 'S5';
            if (/^I286-(CALL-|RET-|JMP-|INT3-|INT-(IMM|PM|TASK)-|INT-TASK$)/i.test(key)) return 'S6';
            if (/^I286-(MOV-SREG-|LEA-|LDS-|LES-|SYSTEM-|STACK-POP-SEG-)/i.test(key)) return 'S7';
        } else {
            if (/^I386-(STRING|REP|IN|OUT)-/i.test(key)) return 'S4';
            if (/^I386-(JCC-|STACK-|INTO-NOT($|-)|(CALL|JMP)-.*(NEAR|FAR-REAL)|RET-(NEAR|FAR-REAL)|IRET-REAL|(INT3|INT-IMM|INTO)-REAL$)/i.test(key)) return 'S5';
            if (/^I386-(CALL|JMP|RET|IRET|INT3|INT-IMM|INTO)-/i.test(key)) return 'S6';
            if (/^I386-(MOV-(SREG|LDS|LES|LFS|LGS|LSS|R32-(CR|DR|TR)|CR|DR|TR)|(ARPL|SYSTEM)-)/i.test(key)) return 'S7';
        }
        return 'S3';
    }

    const keys = new Set();
    const base = { S3: 0, S4: 0, S5: 0, S6: 0, S7: 0 };
    const canonical = { ...base };
    function add(key, section) {
        const normalized = key.toLowerCase();
        if (keys.has(normalized)) fail(`Duplicate canonical key: ${key}`);
        keys.add(normalized);
        canonical[section]++;
    }
    const baseKeys = manifest.base_templates.flatMap(expand);
    for (const key of baseKeys) {
        const section = owner(key);
        add(key, section);
        base[section]++;
    }
    if (keys.size !== manifest.expected.base) fail('Base count mismatch');
    const expected = manifest.expected;
    const axes = is286 ? ['phase', 'bytes'] : ['phase', 'kind'];
    const sets = [...manifest.context_key_sets, ...(is286 ? manifest.combination_context_sets || [] : [])];
    for (const set of sets) {
        const selector = new RegExp(set.base_selector);
        let suffixes = [set.id_suffix];
        for (const axis of axes) {
            if (set[axis] != null) suffixes = set[axis].map(value => set.id_suffix.replaceAll(`{${axis}}`, String(value)));
        }
        for (const key of baseKeys) {
            if (!selector.test(key)) continue;
            for (const suffix of suffixes) add(`${key}-${suffix}`, owner(key));
        }
    }
    if (keys.size !== expected.base + expected.contexts + (is286 ? expected.combinations : 0)) fail('Canonical count mismatch');
    for (const [section, count] of Object.entries(canonical)) {
        if (!count) fail(`Empty implementation partition: ${section}`);
    }
    const prefix = is286 ? 'M5:T436:S1:I286' : 'M5:T437:S1:I386';
    const summary = counts => Object.entries(counts).map(([section, count]) => `:${section}=${count}`).join('');
    console.log(`${prefix}-PARTITION-COMPLETE:PASS:canonical=${keys.size}${summary(canonical)}`);
    console.log(`${prefix}-PARTITION-NO-OVERLAP:PASS:base=${baseKeys.length}${summary(base)}`);
}
