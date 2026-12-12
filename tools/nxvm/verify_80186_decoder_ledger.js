'use strict';

// JS retains structured manifest expansion, negative-lookahead selectors and
// byte-mask decoding. CMD and CMake cannot express this audit as clearly.
const fs = require('node:fs');
const path = require('node:path');
const check = (condition, message) => { if (!condition) throw new Error(message); };
const present = value => value != null && String(value).trim() !== '';
const readJson = file => JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
const normalized = value => String(value).toLowerCase();
const property = (object, name) => Object.entries(object || {})
    .find(([key]) => normalized(key) === normalized(name))?.[1];

function expand(template) {
    const metadata = ['id', 'level', 'source_rule', 'route', 'status', 'batch', 'test', 'overrides'];
    let records = [{ key_id: template.id, axes: {} }];
    for (const [axis, values] of Object.entries(template)) {
        if (metadata.includes(axis) || !Array.isArray(values)) continue;
        records = records.flatMap(record => values.map(value => ({
            key_id: record.key_id.split(`{${axis}}`).join(String(value)),
            axes: { ...record.axes, [axis]: String(value) }
        })));
    }
    return records;
}

function recipe(key, axes) {
    const op = axes.op?.toUpperCase();
    const form = axes.form?.toUpperCase();
    let opcode, modrm = 0xc0, kind = 'direct';
    const matches = pattern => pattern.test(key);
    const pair = table => { [opcode, modrm = 0xc0] = table[form ?? 'AI'] || []; };
    if (matches(/^I186-ADJ-/i)) {
        opcode = { AAA:0x37, AAS:0x3f, AAD:0xd5, AAM:0xd4, CBW:0x98, CWD:0x99, DAA:0x27, DAS:0x2f }[op];
    } else if (matches(/^I186-ALU-/i)) {
        const extension = ['ADD', 'OR', 'ADC', 'SBB', 'AND', 'SUB', 'XOR'].indexOf(op);
        const base = extension * 8;
        pair({ RR:[base + 2, 0xc0], RM:[base + 2, 0], MR:[base, 0],
            RI:[0x80, 0xc0 | extension << 3], MI:[0x80, extension << 3], AI:[base + 4] });
    } else if (matches(/^I186-CMP-/i)) {
        pair({ RR:[0x3a, 0xc0], RM:[0x3a, 0], MR:[0x38, 0], RI:[0x80, 0xf8], MI:[0x80, 0x38], AI:[0x3c] });
    } else if (matches(/^I186-TEST-/i)) {
        pair({ RR:[0x84, 0xc0], RM:[0x84, 0], RI:[0xf6, 0xc0], MI:[0xf6, 0], AI:[0xa8] });
    } else if (matches(/^I186-(INC|DEC)-/i)) {
        pair({ R16:[op === 'DEC' ? 0x48 : 0x40], R8:[0xfe, op === 'DEC' ? 0xc8 : 0xc0], M:[0xfe, op === 'DEC' ? 8 : 0] });
    } else if (matches(/^I186-(NEG|NOT)-/i)) {
        opcode = 0xf6;
        modrm = (form === 'R' ? 0xc0 : 0) | (op === 'NEG' ? 3 : 2) << 3;
    } else if (matches(/^I186-XCHG-/i)) {
        pair({ AXR:[0x91], RR:[0x87, 0xc0], MR:[0x87, 0] });
    } else if (matches(/^I186-MOV-/i)) {
        pair({ 'MOFFS-R':[0xa0], 'MOFFS-W':[0xa2], RR:[0x8a, 0xc0], RM:[0x8a, 0], MR:[0x88, 0],
            RI:[0xb0], MI:[0xc6, 0], 'SREG-TO-R':[0x8c, 0xc0], 'SREG-TO-M':[0x8c, 0],
            'SREG-FROM-R':[0x8e, 0xc0], 'SREG-FROM-M':[0x8e, 0] });
    } else if (matches(/^I186-(LEA|LDS|LES)-M$/i)) {
        opcode = { LEA:0x8d, LDS:0xc5, LES:0xc4 }[op]; modrm = 0;
    } else if (matches(/^I186-PUSH-/i)) {
        pair({ R:[0x50], 'SEG-ES':[6], 'SEG-CS':[0x0e], 'SEG-SS':[0x16], 'SEG-DS':[0x1e],
            M:[0xff, 0x30], IMM16:[0x68], IMM8:[0x6a], F:[0x9c] });
    } else if (matches(/^I186-POP-/i)) {
        pair({ R:[0x58], 'SEG-ES':[7], 'SEG-SS':[0x17], 'SEG-DS':[0x1f], M:[0x8f, 0], F:[0x9d], PUSHA:[0x60], POPA:[0x61] });
    } else if (matches(/^I186-CALL-/i)) {
        pair({ NEAR:[0xe8], FAR:[0x9a], RM16:[0xff, 0xd0], M1616:[0xff, 0x18] });
    } else if (matches(/^I186-JMP-/i)) {
        pair({ SHORT:[0xeb], NEAR:[0xe9], FAR:[0xea], RM16:[0xff, 0xe0], M1616:[0xff, 0x28] });
    } else if (matches(/^I186-JCC-/i)) {
        opcode = 0x70 + ['JO','JNO','JB','JAE','JE','JNE','JBE','JA','JS','JNS','JP','JNP','JL','JGE','JLE','JG'].indexOf(axes.condition?.toUpperCase());
        kind = 'control-outcome';
    } else if (matches(/^I186-(JCXZ|LOOP|LOOPE|LOOPNE)-/i)) {
        opcode = { JCXZ:0xe3, LOOP:0xe2, LOOPE:0xe1, LOOPNE:0xe0 }[op]; kind = 'control-outcome';
    } else if (matches(/^I186-RET-/i)) {
        pair({ NEAR:[0xc3], 'NEAR-IMM':[0xc2], FAR:[0xcb], 'FAR-IMM':[0xca], IRET:[0xcf] });
    } else if (matches(/^I186-(INT3|INT-IMM|INTO-TAKEN|INTO-NOT|IN-IMM|IN-DX|OUT-IMM|OUT-DX|ESC-R|ESC-M|WAIT|HLT)$/i)) {
        opcode = { INT3:0xcc, 'INT-IMM':0xcd, 'INTO-TAKEN':0xce, 'INTO-NOT':0xce, 'IN-IMM':0xe4,
            'IN-DX':0xec, 'OUT-IMM':0xe6, 'OUT-DX':0xee, 'ESC-R':0xd8, 'ESC-M':0xd8, WAIT:0x9b, HLT:0xf4 }[op];
        if (op === 'ESC-M') modrm = 0;
    } else if (/^I186-XLAT$/i.test(key)) {
        opcode = 0xd7;
    } else if (matches(/^I186-(MUL|IMUL|IDIV|DIV)-(?!IMM)/i)) {
        const operation = key.split('-')[1].toUpperCase();
        opcode = /16/i.test(form) ? 0xf7 : 0xf6;
        modrm = (/^R/i.test(form) ? 0xc0 : 0) | { MUL:4, IMUL:5, DIV:6, IDIV:7 }[operation] << 3;
    } else if (matches(/^I186-IMUL-IMM-/i)) {
        opcode = form === 'IMM8' ? 0x6b : 0x69;
    } else if (matches(/^I186-(ROL|ROR|RCL|RCR|SHL|SHR|SAR)-/i)) {
        const extension = { ROL:0, ROR:1, RCL:2, RCR:3, SHL:4, SHR:5, SAR:7 }[op] << 3;
        pair({ R1:[0xd0, 0xc0 | extension], RCL:[0xd2, 0xc0 | extension], M1:[0xd0, extension],
            MCL:[0xd2, extension], RIMM8:[0xc0, 0xc0 | extension], MIMM8:[0xc0, extension] });
    } else if (matches(/^I186-(STRING|REP)-/i)) {
        const base = op.replace(/-REPE|-REPNE/gi, '');
        opcode = { MOVS:0xa4, CMPS:0xa6, STOS:0xaa, LODS:0xac, SCAS:0xae, INS:0x6c, OUTS:0x6e }[base];
        if (axes.width?.toUpperCase() === 'W') opcode++;
        if (matches(/^I186-REP-/i)) kind = 'repeat-prefix';
    } else if (/^I186-BOUND$/i.test(key)) {
        opcode = 0x62; modrm = 0;
    } else if (matches(/^I186-(ENTER-L0|ENTER-L1|ENTER-LN|LEAVE)$/i)) {
        opcode = op === 'LEAVE' ? 0xc9 : 0xc8;
        if (op !== 'LEAVE') kind = 'enter-level';
    } else if (matches(/^I186-FLAG-/i)) {
        opcode = { CLC:0xf8, CLD:0xfc, CLI:0xfa, CMC:0xf5, STC:0xf9, STD:0xfd, STI:0xfb, LAHF:0x9f, SAHF:0x9e, NOP:0x90 }[op];
    }
    check(Number.isInteger(opcode), `No decoder recipe for ${key}`);
    return { opcode, modrm, kind };
}

function partition(opcode) {
    if ([0x26, 0x2e, 0x36, 0x3e, 0xf2, 0xf3].includes(opcode)) return 'prefix';
    if (opcode === 0xf0) return 'semantic-prefix';
    if (opcode >= 0xd8 && opcode <= 0xdf) return 'esc';
    if (opcode === 0x0f || (opcode >= 0x63 && opcode <= 0x67) || opcode === 0xf1) return 'reject';
    return 'retirement';
}

function familySelector(opcode) {
    const within = (first, last) => opcode >= first && opcode <= last;
    if (opcode <= 0x35 && opcode % 8 <= 5) return '^I186-ALU-';
    if (within(0x38, 0x3d)) return '^I186-CMP-';
    if ([6,14,22,30,7,23,31,0x60,0x61,0x68,0x6a,0x8f,0x9c,0x9d].includes(opcode) || within(0x50,0x5f)) return '^I186-(PUSH|POP)-';
    if ([0x27,0x2f,0x37,0x3f,0x98,0x99].includes(opcode)) return '^I186-(ADJ|INC|DEC|NEG|NOT|XCHG)-';
    if (within(0x40,0x4f) || opcode === 0xfe) return '^I186-(INC|DEC)-';
    if (within(0x70,0x7f) || within(0xe0,0xe3)) return '^I186-(JCC|JCXZ|LOOP)';
    if (within(0x80,0x83) || [0x84,0x85,0xa8,0xa9].includes(opcode)) return '^I186-(ALU|CMP|TEST)-';
    if (within(0x86,0x8e) || within(0x90,0x97) || within(0xa0,0xa3) || within(0xb0,0xbf) || [0xc4,0xc5,0xc6,0xc7].includes(opcode)) return '^I186-(MOV|XCHG|LEA|LDS|LES|FLAG-NOP)';
    if ([0x62,0x69,0x6b,0xc0,0xc1,0xc8,0xc9].includes(opcode)) return '^I186-(BOUND|IMUL-IMM|STRING-(INS|OUTS)|REP-(INS|OUTS)|ENTER|LEAVE|PUSH-IMM|POP-(PUSHA|POPA))';
    if ([0x9a,0xe8,0xe9,0xea,0xeb,0xff].includes(opcode)) return '^I186-(CALL|JMP|PUSH|INC|DEC)-';
    if ([0x9b,0x9e,0x9f,0xf4,0xf5,0xf8,0xf9,0xfa,0xfb,0xfc,0xfd].includes(opcode)) return '^I186-(FLAG|WAIT|HLT)';
    if (within(0xa4,0xa7) || within(0xaa,0xaf) || within(0x6c,0x6f)) return '^I186-(STRING|REP)-';
    if ([0xc2,0xc3,0xca,0xcb,0xcc,0xcd,0xce,0xcf].includes(opcode)) return '^I186-(RET|INT)';
    if (within(0xd0,0xd7)) return '^I186-(ROL|ROR|RCL|RCR|SHL|SHR|SAR|XLAT)';
    if (within(0xe4,0xef)) return '^I186-(IN|OUT)-';
    if ([0xf6,0xf7].includes(opcode)) return '^I186-(MUL|IMUL|DIV|IDIV|NEG|NOT)-';
    return null;
}

function verify(manifest, inventory, ledger) {
    check(manifest.profile === '80186' && inventory.lexeme_primary_opcode_count === 247 &&
        inventory.lexeme_opcode_modrm_candidates === 61530, 'Unexpected 80186 manifest or decoder inventory denominator');
    check(/Every 80186 successful-retirement form has an Intel Table 2-9 primary/i.test(ledger) &&
        /M5:T435:S1:80186-FORM-LEDGER:OK/i.test(ledger), 'S1 80186 manual coverage assertion is missing');
    const lines = ledger.split(/\r?\n/);
    const header = lines.indexOf('| families and every accepted form/context | 80186 manual result | class | proposed result | primary-manual locator |');
    check(header >= 0, 'S1 primary-manual locator table is missing');
    const rows = [];
    for (let i = header + 2; i < lines.length && lines[i].startsWith('|'); i++) rows.push(lines[i]);
    check(rows.length === 23, `Unexpected S1 manual row count: ${rows.length}`);
    for (const row of rows) {
        const cells = row.split('|');
        check(cells.length === 7 && present(cells[5]) && /I186-UM-1985, Table 2-9/i.test(cells[5]), `S1 row lacks a primary manual locator: ${row}`);
    }
    const keys = [];
    for (const template of manifest.base_templates) {
        for (const expanded of expand(template)) {
            check(present(template.source_rule) && /Table (1-16|2-9)/i.test(template.source_rule), `No manual rule for ${expanded.key_id}`);
            const encoding = recipe(expanded.key_id, expanded.axes);
            const mask = property(inventory.accepted_modrm_masks, encoding.opcode.toString(16).padStart(2, '0')) || '';
            const byte = Number.parseInt(mask.slice(Math.floor(encoding.modrm / 8) * 2, Math.floor(encoding.modrm / 8) * 2 + 2), 16);
            check(mask.length === 64 && (byte & (1 << (encoding.modrm % 8))) !== 0,
                `Current lexical decoder rejects recipe for ${expanded.key_id}`);
            keys.push({ key_id: expanded.key_id, recipe: encoding,
                status: property(template.overrides, expanded.key_id) ?? template.status,
                source_rule: template.source_rule, route: template.route });
        }
    }
    const canonical = new Map(keys.map(key => [normalized(key.key_id), key]));
    check(keys.length === 279 && canonical.size === 279, `Base-key expansion mismatch: ${keys.length}`);
    for (const set of [...manifest.context_key_sets || [], ...manifest.combination_context_sets || []]) {
        for (const field of ['id_suffix','base_selector','source_rule','route','status','batch','test']) {
            check(present(set[field]), `Context set missing ${field}: ${set.id_suffix}`);
        }
        const suffixes = set.phase == null ? [set.id_suffix] : set.phase.map(phase => set.id_suffix.split('{phase}').join(String(phase)));
        const selector = new RegExp(set.base_selector);
        for (const base of keys) {
            if (!selector.test(base.key_id)) continue;
            for (const suffix of suffixes) {
                const key = normalized(`${base.key_id}-${suffix}`);
                check(!canonical.has(key), `Duplicate canonical context key: ${key}`);
                check(manifest.status_values.some(status => normalized(status) === normalized(set.status)), `Invalid context status for ${key}`);
                canonical.set(key, set);
            }
        }
    }
    check(canonical.size === 616, `Canonical S2 key count mismatch: ${canonical.size}`);
    for (const [key, value] of canonical) {
        check(['status', 'source_rule', 'route'].every(field => present(value[field])), `Incomplete current status for ${key}`);
    }
    const partitions = { prefix:0, 'semantic-prefix':0, esc:0, retirement:0 };
    for (const text of inventory.lexeme_primary_opcodes) {
        const opcode = Number.parseInt(text, 16), kind = partition(opcode);
        check(kind !== 'reject', `Rejected primary opcode appears in inventory: ${text}`);
        if (kind === 'retirement') {
            const selector = familySelector(opcode);
            check(selector && keys.some(key => new RegExp(selector, 'i').test(key.key_id)), `Unmapped successful primary opcode: ${text}`);
        }
        partitions[kind]++;
    }
    check(partitions.prefix === 6 && partitions['semantic-prefix'] === 0 && partitions.esc === 8 && partitions.retirement === 233, 'Primary partition mismatch');
    const countStatuses = values => {
        const counts = {};
        for (const value of values) {
            const status = normalized(value.status);
            counts[status] = (counts[status] || 0) + 1;
        }
        return counts;
    };
    const counts = countStatuses(keys);
    check(!counts.conforming && !counts['wrong-value'] && !counts.unallocated && counts['missing-test'] === 279, 'S9 base status counts are not reconciled');
    const statuses = countStatuses(canonical.values());
    return [
        'M5:T435:S6:I186-MANUAL-DECODER-PARTITION:OK:247:233:8:6',
        'M5:T435:S6:I186-S1-PRIMARY-LOCATORS:PASS:23',
        'M5:T435:S6:I186-DECODER-LEDGER-ZERO-DIFFERENCE:PASS:279',
        'M5:T435:S9:I186-S2-STATUS-PROGRESS:PASS:0:0:0:279',
        `M5:T435:S6:I186-S2-CANONICAL-STATUS-RECONCILED:PASS:616:${statuses['wrong-value'] ?? ''}:${statuses.unallocated ?? ''}:${statuses['missing-input'] ?? ''}:${statuses['missing-test'] ?? ''}`
    ];
}

module.exports = { expand, recipe, verify };
if (require.main === module) {
    try {
        const directory = path.join('docs/nxvm/etc/cpu-timing');
        const [manifest = path.join(directory, 't435-s2-80186-timing-manifest.json'),
            inventory = path.join(directory, 't435-s6-80186-decoder-inventory.json'),
            ledger = path.join(directory, 't435-s1-80186-ledger.md'), ...extra] = process.argv.slice(2);
        check(!extra.length, 'Usage: node verify_80186_decoder_ledger.js [manifest [inventory [ledger]]]');
        console.log(verify(readJson(manifest), readJson(inventory), fs.readFileSync(ledger, 'utf8')).join('\n'));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
