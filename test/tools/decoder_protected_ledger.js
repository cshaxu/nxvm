'use strict';

const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { verify } = require('../../tools/nxvm/verify_protected_decoder_ledger');
const directory = path.resolve(__dirname, '../../docs/nxvm/etc/cpu-timing');
const json = file => JSON.parse(fs.readFileSync(path.join(directory, file), 'utf8'));

function inputs(profile) {
    const cpu = profile === '80286' ? '80286' : '80386';
    return {
        manifest: json(`t435-s2-${cpu}-timing-manifest.json`),
        inventory: json(`t435-s${cpu === '80286' ? 7 : 8}-${cpu}-decoder-inventory.json`),
        ledger: fs.readFileSync(path.join(directory, `t435-s1-${cpu}-ledger.md`), 'utf8')
    };
}

function cases(profile) {
    const result = [
        ['baseline', () => {}, true],
        ['profile', m => { m.profile = '8086'; }],
        ['denominator', (m, i) => { i.lexeme_opcode_modrm_candidates--; }],
        ['locators', (m, i, l) => l.replaceAll(/I(286|386DX)-PRM-/g, 'removed-')],
        ['unknown-recipe', m => { m.base_templates[0].id = 'UNKNOWN-{op}'; }],
        ['primary-mask', (m, i) => { i.accepted_modrm_masks['37'] = '0'.repeat(64); }],
        ['escaped-mask', (m, i) => { i.accepted_0f_modrm_masks['00'] = '0'.repeat(64); }],
        ['duplicate-base', m => { m.base_templates.push(m.base_templates[0]); }],
        ['unpartitioned-primary', (m, i) => {
            if (profile === '80286') i.lexeme_primary_opcodes.push('F1');
            else i.accepted_modrm_masks.F1 = 'F'.repeat(64);
        }],
        ['canonical-count', m => { m.context_key_sets.pop(); }],
        ['base-status', m => { m.base_templates[0].status = 'conforming'; }]
    ];
    if (profile === '80286') result.push(
        ['source-rule', m => { m.base_templates[0].source_rule = ''; }],
        ['manual-assertion', (m, i, l) => l.replace('M5:T435:S1:80286-FORM-LEDGER:OK', 'removed')],
        ['context-field', m => { m.context_key_sets[0].batch = ''; }],
        ['duplicate-context', m => { m.context_key_sets.push(m.context_key_sets[0]); }],
        ['empty-route', m => { m.base_templates[0].route = ''; }]
    );
    else result.push(
        ['escaped-partition', (m, i) => { i.accepted_0f_modrm_masks.FF = 'F'.repeat(64); }],
        ['canonical-status', m => { m.context_key_sets[0].status = 'conforming'; }]
    );
    return result;
}

function expected(profile) {
    return profile === '80286' ? [
        'M5:T435:S7:I286-MANUAL-DECODER-PARTITION:OK:base=286:primary=249',
        'M5:T435:S7:I286-DECODER-LEDGER-ZERO-DIFFERENCE:PASS:canonical=771',
        'M5:T435:S7:I286-S2-CANONICAL-STATUS-RECONCILED:PASS:missing-test=239:missing-input=47:unallocated=0'
    ] : [
        'M5:T435:S8:I386-MANUAL-DECODER-PARTITION:OK:base=451:primary=253',
        'M5:T435:S8:I386-DECODER-LEDGER-ZERO-DIFFERENCE:PASS:canonical=1413',
        'M5:T435:S8:I386-S2-CANONICAL-STATUS-RECONCILED:PASS:missing-test=258:missing-input=192:unallocated=1',
        'M5:T435:S8:I386-CANONICAL-STATUS-RECONCILED:PASS:missing-test=339:missing-input=1054:unallocated=20'
    ];
}

module.exports = { inputs, cases, expected };
if (require.main === module) {
    let count = 0;
    for (const profile of ['80286', '80386DX']) {
        for (const [name, mutate, pass = false] of cases(profile)) {
            const { manifest, inventory, ledger } = inputs(profile);
            const candidateLedger = mutate(manifest, inventory, ledger) ?? ledger;
            const run = () => verify(profile, manifest, inventory, candidateLedger);
            if (pass) assert.deepEqual(run(), expected(profile));
            else assert.throws(run, Error, `${profile} ${name}`);
            count++;
        }
    }
    console.log(`Protected decoder ledgers: ${count} contract cases passed`);
}
