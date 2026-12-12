'use strict';

const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { build, catalog, defaultFiles } = require('../../tools/nxvm/cpu_timing_manifest');
const inputs = () => defaultFiles.map(file => JSON.parse(fs.readFileSync(file, 'utf8')));
const cases = [
    ['baseline', () => {}, true],
    ['schema', values => { values[0].schema = 'unknown'; }],
    ['missing-base-field', values => { values[0].base_templates[0].source_rule = ''; }],
    ['base-count', values => { values[0].expected.base++; }],
    ['duplicate-base', values => { values[0].base_templates.push(values[0].base_templates[0]); }],
    ['base-status', values => { values[0].base_templates[0].status = 'unknown'; }],
    ['context-field', values => { values[0].context_key_sets[0].route = ''; }],
    ['context-status', values => { values[0].context_key_sets[0].status = 'unknown'; }],
    ['duplicate-context', values => { values[0].context_key_sets.push(values[0].context_key_sets[0]); }],
    ['canonical-count', values => { values[0].expected.contexts++; }],
    ['derived-profile', values => { values[1].profile = ''; }],
    ['derived-parent-count', values => { values[1].expected.base++; }],
    ['derived-prefix', values => { values[1].key_prefix_from = 'INVALID-'; }],
    ['derived-collision', values => { values[1].key_prefix_to = values[1].key_prefix_from; }],
    ['derived-empty-overrides', values => { values[1].status_overrides = []; }, true],
    ['derived-explicit-override', values => { values[1].status_overrides = [{key_pattern:'.*',status:'missing-test'}]; }, true]
];

module.exports = { inputs, cases };
if (require.main === module) {
    const parent = path.resolve(process.argv[2] || 'build/t594-s55');
    fs.mkdirSync(parent, {recursive:true});
    const scratch = fs.mkdtempSync(path.join(parent, 'timing-contract-'));
    try {
        for (const [name, mutate, pass = false] of cases) {
            const manifests = inputs();
            mutate(manifests);
            const files = manifests.map((manifest, index) => {
                const file = path.join(scratch, `${index}.json`);
                fs.writeFileSync(file, JSON.stringify(manifest));
                return file;
            });
            if (!pass) { assert.throws(() => build(files), Error, name); continue; }
            const records = build(files);
            assert.equal(records.length, 4906);
            assert.equal(new Set(records.map(record => record.key_id.toLowerCase())).size, 4906);
            const output = catalog(records);
            assert.equal(output, catalog(build(files)), 'Repeated output must be byte stable');
            const rows = output.split('\r\n').slice(1, -1).map(line =>
                JSON.parse(line.trim().replace(/^\{/, '[').replace(/\},$/, ']')));
            assert.deepEqual(rows, records.map(record =>
                [record.key_id, record.profile, record.level, record.source_rule, record.context]));
            if (name === 'derived-empty-overrides') {
                const parentByKey = new Map(records.map(record => [record.key_id, record]));
                for (const record of records.filter(record => record.profile === '8088')) {
                    const key = manifests[1].key_prefix_from + record.key_id.slice(manifests[1].key_prefix_to.length);
                    assert.equal(record.status, parentByKey.get(key).status);
                }
            } else if (name === 'derived-explicit-override') {
                assert(records.filter(record => record.profile === '8088').every(record => record.status === 'missing-test'));
            } else {
                assert(records.filter(record => record.profile === '8088').every(record => record.status === ''));
            }
        }
        console.log(`CPU timing manifest: ${cases.length} contract cases passed`);
    } finally {
        fs.rmSync(scratch, {recursive:true});
    }
}
