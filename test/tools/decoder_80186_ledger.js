'use strict';
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { verify } = require('../../tools/nxvm/verify_80186_decoder_ledger');
const source = path.resolve(__dirname, '../../docs/nxvm/etc/cpu-timing');
const json = name => JSON.parse(fs.readFileSync(path.join(source, name), 'utf8'));
const manifest = json('t435-s2-80186-timing-manifest.json');
const inventory = json('t435-s6-80186-decoder-inventory.json');
const ledger = fs.readFileSync(path.join(source, 't435-s1-80186-ledger.md'), 'utf8');
assert.deepEqual(verify(manifest, inventory, ledger), [
    'M5:T435:S6:I186-MANUAL-DECODER-PARTITION:OK:247:233:8:6',
    'M5:T435:S6:I186-S1-PRIMARY-LOCATORS:PASS:23',
    'M5:T435:S6:I186-DECODER-LEDGER-ZERO-DIFFERENCE:PASS:279',
    'M5:T435:S9:I186-S2-STATUS-PROGRESS:PASS:0:0:0:279',
    'M5:T435:S6:I186-S2-CANONICAL-STATUS-RECONCILED:PASS:616::::279'
]);
console.log('Historical 80186 ledger passed');
