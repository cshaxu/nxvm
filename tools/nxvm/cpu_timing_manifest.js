'use strict';

// JS owns structured expansion, lookahead selectors and derived-profile joins.
// Stable key order replaces the legacy runtime-dependent hashtable traversal.
const fs = require('node:fs');
const path = require('node:path');
const root = path.resolve(__dirname, '../..');
const defaultFiles = [
    't435-s2-8086-timing-manifest.json', 't512-s5-8088-timing-manifest.json',
    't435-s2-80186-timing-manifest.json', 't435-s2-80286-timing-manifest.json',
    't435-s2-80386-timing-manifest.json'
].map(name => path.join(root, 'docs/nxvm/etc/cpu-timing', name));
const metadata = new Set(['id', 'level', 'source_rule', 'route', 'status', 'batch', 'test',
    'overrides', 'base_selector', 'id_suffix', 'phase', 'kind', 'bytes', 'count', 'default_status', 'string_status']);
const check = (condition, message) => { if (!condition) throw new Error(message); };
const present = value => value != null && String(value).trim() !== '';
const fold = value => String(value ?? '').toLowerCase();
const text = value => String(value ?? '');
const replace = (value, from, to) => text(value).split(from).join(to);
function required(item, fields) {
    for (const field of fields) check(present(item?.[field]), `Missing ${field}`);
}

function expand(template) {
    let keys = [text(template.id)];
    for (const [axis, values] of Object.entries(template)) {
        if (metadata.has(axis) || !Array.isArray(values)) continue;
        keys = keys.flatMap(key => values.map(value => replace(key, `{${axis}}`, text(value))));
    }
    return keys;
}

function record(profile, key, level, source, route, status, batch, test, context) {
    check([key, level, source, route, status, batch, test, context].every(present), `Empty canonical field: ${key}`);
    return {
        key_id:key, profile, level, encoding:`decoder-form:${key}`, context,
        source_rule:source, current_route:route, current_ticks:'not-observed',
        source_timing_unallocated:fold(status) === 'unallocated',
        implementation_batch:batch, regression_id:replace(test, '{id}', key), status
    };
}

function load(file) {
    return JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
}

function build(files = defaultFiles) {
    return buildManifests(files.map(load), files);
}

function buildManifests(manifests, files = defaultFiles) {
    const records = [], derived = [], index = new Set();
    const add = item => {
        const key = fold(item.key_id);
        check(!index.has(key), `Duplicate generated key: ${item.key_id}`);
        index.add(key);
        records.push(item);
    };
    const total = manifest => Number(manifest.expected.base) + Number(manifest.expected.contexts) + Number(manifest.expected.combinations);
    for (const [position, manifest] of manifests.entries()) {
        if (manifest.schema === 'nxvm.cpu-timing-derived-manifest.v1') {
            required(manifest, ['profile', 'base_profile', 'key_prefix_from', 'key_prefix_to']);
            derived.push(manifest);
            continue;
        }
        check(manifest.schema === 'nxvm.cpu-timing-manifest.v1' && present(manifest.profile), `Unexpected manifest: ${files[position]}`);
        const base = new Map();
        let count = 0;
        const validStatus = status => manifest.status_values.some(value => fold(value) === fold(status));
        for (const template of manifest.base_templates) {
            required(template, ['id', 'level', 'source_rule', 'route', 'status', 'batch', 'test']);
            for (const key of expand(template)) {
                check(!base.has(fold(key)), `Duplicate base key: ${key}`);
                const override = Object.entries(template.overrides || {}).find(([name]) => fold(name) === fold(key));
                const status = text(override ? override[1] : template.status);
                check(validStatus(status), `Unknown status for ${key}`);
                const item = record(manifest.profile, key, template.level, template.source_rule,
                    template.route, status, template.batch, template.test, 'BASE');
                base.set(fold(key), item);
                add(item);
                count++;
            }
        }
        check(base.size === Number(manifest.expected.base), `${manifest.profile} base count mismatch: ${base.size}`);
        for (const property of ['context_key_sets', 'combination_context_sets']) {
            for (const set of manifest[property] || []) {
                const defaults = property === 'combination_context_sets' ? manifest.combination_defaults || {} : {};
                required(set, ['id_suffix', 'base_selector']);
                for (const field of ['source_rule', 'route', 'batch', 'test']) {
                    check(present(set[field]) || present(defaults[field]), `${manifest.profile} context missing ${field}`);
                }
                let suffixes = [text(set.id_suffix)];
                for (const axis of ['phase', 'kind', 'bytes']) {
                    if (set[axis] != null) suffixes = set[axis].map(value => replace(set.id_suffix, `{${axis}}`, text(value)));
                }
                const selector = new RegExp(set.base_selector);
                for (const parent of base.values()) {
                    if (!selector.test(parent.key_id)) continue;
                    for (const suffix of suffixes) {
                        const key = `${parent.key_id}-${suffix}`;
                        const status = text(set.status ?? (/-(STRING|REP)-/i.test(parent.key_id) ? set.string_status : set.default_status));
                        check(validStatus(status), `Unknown context status for ${key}`);
                        add(record(manifest.profile, key, parent.level, set.source_rule ?? defaults.source_rule,
                            set.route ?? defaults.route, status, set.batch ?? defaults.batch, set.test ?? defaults.test, suffix));
                        count++;
                    }
                }
            }
        }
        check(count === total(manifest), `${manifest.profile} canonical count mismatch: ${count}`);
    }
    for (const manifest of derived) {
        const parents = records.filter(item => fold(item.profile) === fold(manifest.base_profile));
        check(parents.length === total(manifest), `${manifest.profile} parent corpus mismatch: ${parents.length}`);
        for (const parent of parents) {
            check(parent.key_id.startsWith(manifest.key_prefix_from), `${manifest.profile} missing derived prefix: ${parent.key_id}`);
            let status = parent.status;
            // Legacy @($null) visits one null override: its empty pattern matches
            // every key and sets the status to an empty string. Preserve this
            // existing metadata behavior; this migration does not redefine it.
            for (const override of manifest.status_overrides ?? [null]) {
                if (new RegExp(text(override?.key_pattern), 'i').test(parent.key_id)) {
                    status = text(override?.status);
                    break;
                }
            }
            add({...parent,
                key_id:manifest.key_prefix_to + parent.key_id.slice(manifest.key_prefix_from.length),
                profile:manifest.profile, status, source_timing_unallocated:fold(status) === 'unallocated',
                regression_id:replace(parent.regression_id, manifest.key_prefix_from, manifest.key_prefix_to)
            });
        }
    }
    return records.sort((left, right) => left.key_id < right.key_id ? -1 : left.key_id > right.key_id ? 1 : 0);
}

function catalog(records) {
    const escape = value => text(value).replace(/"/g, '\\"');
    const lines = ['/* Generated from the five canonical CPU timing manifests. Do not edit. */'];
    for (const item of records) {
        const fields = ['key_id', 'profile', 'level', 'source_rule', 'context'];
        lines.push(`    { ${fields.map(field => `"${escape(item[field])}"`).join(', ')} },`);
    }
    return lines.join('\r\n') + '\r\n';
}

module.exports = { build, buildManifests, catalog, defaultFiles, load };
if (require.main === module) {
    try {
        const args = process.argv.slice(2);
        const emit = args[0] === '--emit';
        const write = args[0] === '--catalog';
        if (emit || write) args.shift();
        const output = write ? args.shift() : null;
        check(!write || present(output), '--catalog requires an output path');
        check(args.every(file => !file.startsWith('--')), 'Unknown option');
        const files = args.length ? args : defaultFiles;
        const records = build(files);
        if (write) {
            fs.mkdirSync(path.dirname(path.resolve(output)), {recursive:true});
            fs.writeFileSync(output, catalog(records), 'utf8');
        } else if (emit) {
            console.log(JSON.stringify(records));
        } else {
            for (const profile of [...new Set(records.map(item => item.profile))].sort()) {
                console.log(`${profile} canonical_keys=${records.filter(item => item.profile === profile).length}`);
            }
            console.log(`CPU timing manifest contract: profiles=${files.length} canonical_keys=${records.length} base=${records.filter(item => item.context === 'BASE').length} nonconforming=${records.filter(item => fold(item.status) !== 'conforming').length}`);
        }
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
