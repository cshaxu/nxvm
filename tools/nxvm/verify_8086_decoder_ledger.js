'use strict';

// The ledger compares native evidence and product sources against the
// canonical decoder corpus. JS shares the catalog and JSON readers.
const fs = require('node:fs');
const path = require('node:path');
const { readExpected, readJson, verify } = require('./verify_cpu_timing_results');
const root = path.resolve(__dirname, '../..');
const timing = path.join(root, 'docs/nxvm/etc/cpu-timing');
const read = (directory, name) => fs.readFileSync(path.join(directory, name), 'utf8');
const check = (condition, message) => {
    if (!condition) throw new Error(message);
};

function verifyLedger(catalog, { results }) {
    const expected = readExpected(catalog, '8086');
    check(expected.size === 1053, '8086 canonical corpus must contain 1053 keys');
    for (const key of ['i86-xlat', 'i86-xlat-segment', 'i86-pop-seg-cs']) {
        check(expected.has(key), `Corrective decoder key missing: ${key}`);
    }
    const sources = path.join(root, 'src/x86-core-soft/cpu');
    const decoder = read(sources, 'cpu_instructions.c');
    const model = read(sources, 'cpu_timing_model.c');
    const ledger = read(timing, 't435-s1-8086-ledger.md');
    const contract = read(timing, 't435-s5-8086-decoder-reconciliation-contract.md');
    for (const term of ['227 direct', 'six segment/repeat prefix bytes',
        '8086-only `POP CS`', '`00`--`05`', '`F6`, `F7` `/2`--`/7`',
        '`26`, `2E`, `36`, and `3E`', '`F0` selects the +2 LOCK term']) {
        check(contract.includes(term), `Decoder contract is missing: ${term}`);
    }
    const inventory = readJson(path.join(timing, 't435-s5-8086-decoder-inventory.json'));
    const ranges = [[0x00, 0x5f], [0x70, 0xbf], [0xc2, 0xc7], [0xca, 0xcf],
        [0xd0, 0xd5], [0xd7, 0xdf], [0xe0, 0xef], [0xf2, 0xff]];
    const opcodes = new Set();
    for (const [first, last] of ranges) {
        for (let i = first; i <= last; i++) opcodes.add(i.toString(16).padStart(2, '0'));
    }
    const observed = inventory.lexeme_primary_opcodes.map(opcode => opcode.toLowerCase());
    check(inventory.lexeme_opcode_modrm_candidates === 57926 && observed.length === 233 &&
        new Set(observed).size === opcodes.size && observed.every(opcode => opcodes.has(opcode)),
    '8086 decoder lexeme opcode universe differs from the reconciliation contract');
    check(inventory.semantic_only_prefixes.length === 1 && inventory.semantic_only_prefixes[0].toLowerCase() === 'f0',
        '8086 decoder LOCK-prefix inventory differs from the reconciliation contract');
    const sourceChecks = [
        [/case 0xd7:\s*x86_core_soft_cpu_xlat\(context\);\s*break;/i, decoder],
        [/X86_CORE_SOFT_CPU_SOURCE_TIMING_8086_XLAT/i, model], [/\*out_ticks = 11u/i, model],
        [/\| `XLAT source-table` \| 11 \| exact/i, ledger],
        [/case 0x0f:\s*x86_core_soft_cpu_ins_0f\(context\);\s*break;/i, decoder],
        [/(context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_8086|x86_core_soft_cpu_profile_has_8086_semantics\(context->cpu_profile\))\)\s*\r?\n\s*x86_core_soft_cpu_pop_cs\(context\);/i, decoder],
        [/case 0x0fu:/i, model], [/context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_8086\) break;/i, model],
        [/X86_CORE_SOFT_CPU_SOURCE_TIMING_POP_REGISTER/i, model], [/8086-only `POP CS` \(`0F`\)/i, ledger]
    ];
    check(sourceChecks.every(([pattern, text]) => pattern.test(text)),
        'XLAT and 8086 POP CS decoder, L3 source rules, and timing selectors are not jointly present');
    const keys = new Set(results.map(row => String(row.key_id).toLowerCase()));
    check(results.length === expected.size && keys.size === expected.size && [...keys].every(key => expected.has(key)),
        '8086 decoder/S1/S2 canonical key set differs from the runtime result set');
    for (const row of results) {
        check(row.passed && !row.source_timing_unallocated && /^S1:/i.test(row.source_rule ?? ''),
            `Decoder key lacks a classified S1-backed runtime result: ${row.key_id}`);
    }
    check(contract.includes('M5:T435:S5:I86-DECODER-LEDGER-ZERO-DIFFERENCE:OK'),
        'Decoder contract does not record its zero-difference closure');
    console.log('I86-XLAT-CORRECTION-SLICE:PASS');
    console.log('I86-DECODER-LEDGER-ZERO-DIFFERENCE:PASS:1053');
}

function run(binary) {
    const result = require('node:child_process').spawnSync(binary, [], {
        stdio: ['ignore', 'inherit', 'pipe'], encoding: 'utf8', maxBuffer: 8 * 1024 * 1024
    });
    if (result.error) throw result.error;
    check(result.status === 0, binary + ' failed: ' + result.stderr);
    return JSON.parse(result.stderr);
}

try {
    const [catalog, first, second, ...extra] = process.argv.slice(2);
    check(catalog && first && !extra.length,
        'Usage: node verify_8086_decoder_ledger.js <catalog.inc> <results.json> | <8086-runner> <8088-runner>');
    const base = second ? run(first) : readJson(first);
    verifyLedger(catalog, base);
    if (second) {
        verify('8086', catalog, base);
        verify('8088', catalog, run(second), base);
    }
} catch (error) {
    console.error(error.message);
    process.exitCode = 1;
}
