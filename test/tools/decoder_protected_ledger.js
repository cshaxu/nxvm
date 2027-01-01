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

for (const profile of ['80286', '80386DX']) {
    const { manifest, inventory, ledger } = inputs(profile);
    assert.deepEqual(verify(profile, manifest, inventory, ledger), expected(profile));
}
console.log('Protected decoder ledgers passed');
