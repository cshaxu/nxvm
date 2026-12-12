'use strict';
// Exercise the historical ledger's independent rejection boundaries.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { verify } = require('../../tools/nxvm/verify_80186_decoder_ledger');
const source = path.resolve(__dirname, '../../docs/nxvm/etc/cpu-timing');
const json = name => JSON.parse(fs.readFileSync(path.join(source, name), 'utf8'));
const manifest = json('t435-s2-80186-timing-manifest.json');
const inventory = json('t435-s6-80186-decoder-inventory.json');
const ledger = fs.readFileSync(path.join(source, 't435-s1-80186-ledger.md'), 'utf8');
const cases = [
    ['baseline', () => {}, true],
    ['profile', m => {m.profile='8086';}],
    ['inventory-count', (m,i) => {i.lexeme_primary_opcode_count=246;}],
    ['manual-assertion', (m,i,l) => l.replace('M5:T435:S1:80186-FORM-LEDGER:OK','removed')],
    ['locator', (m,i,l) => l.replaceAll('I186-UM-1985, Table 2-9','removed')],
    ['source-rule', m => {m.base_templates[0].source_rule='none';}],
    ['missing-recipe', m => {m.base_templates[0].id='UNKNOWN-{op}';}],
    ['decoder-mask', (m,i) => {i.accepted_modrm_masks['37']='0'.repeat(64);}],
    ['duplicate-base', m => {m.base_templates.push(m.base_templates[0]);}],
    ['missing-context-field', m => {m.context_key_sets[0].batch='';}],
    ['duplicate-context', m => {m.context_key_sets.push(m.context_key_sets[0]);}],
    ['context-status', m => {m.context_key_sets[0].status='bad';}],
    ['context-count', m => {m.context_key_sets.pop();}],
    ['empty-route', m => {m.base_templates[0].route='';}],
    ['rejected-opcode', (m,i) => {i.lexeme_primary_opcodes.push('0F');}],
    ['prefix-count', (m,i) => {i.lexeme_primary_opcodes.push('26');}],
    ['base-status', m => {m.base_templates[0].status='conforming';}]
];
for (const [name, mutate, pass = false] of cases) {
    const candidateManifest = structuredClone(manifest);
    const candidateInventory = structuredClone(inventory);
    const candidateLedger = mutate(candidateManifest, candidateInventory, ledger) ?? ledger;
    const run = () => verify(candidateManifest, candidateInventory, candidateLedger);
    if (pass) {
        assert.deepEqual(run(), [
            'M5:T435:S6:I186-MANUAL-DECODER-PARTITION:OK:247:233:8:6',
            'M5:T435:S6:I186-S1-PRIMARY-LOCATORS:PASS:23',
            'M5:T435:S6:I186-DECODER-LEDGER-ZERO-DIFFERENCE:PASS:279',
            'M5:T435:S9:I186-S2-STATUS-PROGRESS:PASS:0:0:0:279',
            'M5:T435:S6:I186-S2-CANONICAL-STATUS-RECONCILED:PASS:616::::279'
        ]);
    } else {
        assert.throws(run, Error, name);
    }
}
console.log('Historical 80186 ledger: 17 contract cases passed');
