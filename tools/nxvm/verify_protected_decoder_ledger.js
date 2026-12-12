'use strict';

// Structured manifests, regex selectors and opcode/ModR/M masks require JS.
// The two protected-mode ledgers share their inherited 80186 recipes; profile
// differences below preserve each historical audit's representative encoding.
const fs = require('node:fs');
const path = require('node:path');
const { expand, recipe: recipe186 } = require('./verify_80186_decoder_ledger');
const check = (condition, message) => { if (!condition) throw new Error(message); };
const lower = value => String(value).toLowerCase();
const present = value => value != null && String(value).trim() !== '';
const lookup = (object, key) => Object.entries(object || {}).find(([name]) => lower(name) === lower(key))?.[1];

function systemRecipe(operation, register) {
    const escape = { LAR:2, LSL:3, VERR:0, VERW:0, LGDT:1, LIDT:1, SGDT:1, SIDT:1,
        LLDT:0, LTR:0, LMSW:1, SLDT:0, SMSW:1, STR:0, CLTS:6 }[operation];
    const extension = { VERR:4, VERW:5, LGDT:2, LIDT:3, SGDT:0, SIDT:1, LLDT:2, LTR:3,
        LMSW:6, SLDT:0, SMSW:4, STR:1 }[operation] || 0;
    return { opcode:null, modrm:operation === 'CLTS' ? 0 : (register ? 0xc0 : 0) | extension << 3, escape };
}

function recipe286(key, axes) {
    const op = axes.op?.toUpperCase(), form = axes.form?.toUpperCase();
    const route = axes.path?.toUpperCase() || '';
    const inherited = { ...axes, op, form };
    let inheritedKey = key.replace(/^I286-/i, 'I186-');
    let opcode = null, modrm = 0xc0;
    if (/^I286-SYSTEM-/i.test(key)) {
        return systemRecipe(op ?? key.split('-')[2].toUpperCase(), form === 'R');
    } else if (/^I286-(LEA|LDS|LES)-/i.test(key)) {
        opcode = {LEA:0x8d, LDS:0xc5, LES:0xc4}[op]; modrm = 0;
    } else if (/^I286-STACK-/i.test(key)) {
        opcode = { 'PUSH-R':0x50, 'PUSH-SEG':6, 'PUSH-M':0xff, 'PUSH-IMM':0x68, PUSHA:0x60,
            PUSHF:0x9c, 'POP-R':0x58, 'POP-SEG-REAL':7, 'POP-SEG-PM':7, 'POP-M':0x8f,
            POPA:0x61, POPF:0x9d, LEAVE:0xc9 }[op];
        if (op === 'PUSH-M') modrm = 0x30;
        if (op === 'POP-M') modrm = 0;
    } else if (/^I286-CALL-/i.test(key)) {
        if (/NEAR/.test(route)) {
            opcode = route === 'NEAR-RM' ? 0xff : 0xe8;
            if (route === 'NEAR-RM') modrm = 0xd0;
        } else if (/FAR|GATE|TASK/.test(route)) {
            opcode = /M/.test(route) ? 0xff : 0x9a;
            if (/M/.test(route)) modrm = 0x18;
        }
    } else if (/^I286-RET-/i.test(key)) {
        opcode = route === 'NEAR' ? 0xc3 : route === 'NEAR-IMM' ? 0xc2 : /IRET/.test(route) ? 0xcf : 0xcb;
    } else if (/^I286-JMP-/i.test(key)) {
        opcode = route === 'NEAR' ? 0xe9 : route === 'RM' ? 0xff : /FAR|GATE|TASK/.test(route) ? 0xea : null;
        if (route === 'RM') modrm = 0xe0;
    } else if (/^I286-INTO-/i.test(key)) {
        opcode = 0xce;
    } else if (/^I286-INT/i.test(key)) {
        opcode = /INT-IMM/i.test(key) ? 0xcd : 0xcc;
    } else if (/^I286-(IN|OUT)-(IMM|DX)/i.test(key)) {
        opcode = { 'IN-IMM':0xe4, 'IN-DX':0xec, 'OUT-IMM':0xe6, 'OUT-DX':0xee }[key.slice(5).toUpperCase().match(/^(IN|OUT)-(IMM|DX)/)[0]];
    } else if (/^I286-ENTER-/i.test(key)) {
        opcode = 0xc8;
    } else if (/^I286-(ESC|WAIT|HLT|BOUND|ARPL)$/i.test(key)) {
        opcode = { ESC:0xd8, WAIT:0x9b, HLT:0xf4, BOUND:0x62, ARPL:0x63 }[op];
        if (op === 'BOUND') modrm = 0;
    } else if (/^I286-IMUL-IMM-/i.test(key)) {
        opcode = /^IMM8/.test(form) ? 0x6b : 0x69;
        modrm = /-R$/.test(form) ? 0xc0 : 0;
    } else {
        if (/^I286-(ALU|CMP|TEST)-/i.test(key) && form === 'RMI') inherited.form = 'MI';
        if (/^I286-(INC|DEC)-/i.test(key)) inherited.form = form === 'R' ? 'R16' : 'M';
        if (/^I286-(ROL|ROR|RCL|RCR|SHL|SHR|SAR)-/i.test(key)) {
            inherited.form = { RM1:'M1', RMCL:'MCL', RMIMM8:'MIMM8' }[form];
        }
        if (/^I286-MOV-/i.test(key)) {
            inherited.form = { 'SREG-STORE':'SREG-TO-M', 'SREG-LOAD-REAL':'SREG-FROM-M', 'SREG-LOAD-PM':'SREG-FROM-M' }[form] ?? form;
        }
        if (/^I286-(CLC|CLD|CMC|STC|STD|STI|CLI|LAHF|SAHF|NOP)$/i.test(key)) inheritedKey = `I186-FLAG-${op}`;
        ({ opcode, modrm } = recipe186(inheritedKey, inherited));
    }
    check(opcode != null, `No recipe for ${key}`);
    return { opcode, modrm, escape:null };
}

function recipe386(key, axes) {
    const op = axes.op?.toUpperCase(), form = axes.form?.toUpperCase() || '';
    const route = axes.path?.toUpperCase() || '';
    let opcode = null, modrm = 0xc0, escaped = null;
    if (/^I386-(ADJ|FLAG)-/i.test(key)) {
        const inheritedOp = { CWDE:'CBW', CDQ:'CWD' }[op] ?? op;
        ({opcode, modrm} = recipe186(key.replace(/^I386-/i, 'I186-'), {...axes, op:inheritedOp}));
    } else if (/^I386-ALU-(CMP|TEST)-/i.test(key)) {
        opcode = op === 'CMP' ? 0x3a : 0x84;
        if (form === 'MR') opcode -= 2;
        if (form === 'AI') opcode = op === 'CMP' ? 0x3c : 0xa8;
        if (form === 'RMI') {
            opcode = op === 'CMP' ? 0x80 : 0xf6;
            modrm = op === 'CMP' ? 0x38 : 0;
        } else if (form === 'RM') modrm = 0;
    } else if (/^I386-ALU-(ADC|ADD|AND|OR|SBB|SUB|XOR)-/i.test(key)) {
        ({opcode, modrm} = recipe286(key.replace(/^I386-/i, 'I286-'), axes));
    } else if (/^I386-(INC|DEC|NEG|NOT|XCHG)-/i.test(key)) {
        const inherited = {...axes, form:op === 'XCHG' ? (form === 'R' ? 'RR' : 'MR') : form};
        ({opcode, modrm} = recipe286(key.replace(/^I386-/i, 'I286-'), inherited));
    } else if (/^I386-(MUL|IMUL1|DIV|IDIV)-/i.test(key)) {
        opcode = /8/.test(form) ? 0xf6 : 0xf7;
        modrm = (/^R/.test(form) ? 0xc0 : 0) | { MUL:4, IMUL1:5, DIV:6, IDIV:7 }[op] << 3;
    } else if (/^I386-IMUL2-/i.test(key)) {
        escaped = 0xaf; modrm = /^RR/.test(form) ? 0xc0 : 0;
    } else if (/^I386-IMUL3-/i.test(key)) {
        opcode = /IMM8/.test(form) ? 0x6b : 0x69;
        modrm = /^RR/.test(form) ? 0xc0 : 0;
    } else if (/^I386-(ROL|ROR|RCL|RCR|SHL|SHR|SAR|SHLD|SHRD)-/i.test(key)) {
        modrm = ({ ROL:0, ROR:1, RCL:2, RCR:3, SHL:4, SHR:5, SAR:7 }[op] || 0) << 3;
        if (op === 'SHLD' || op === 'SHRD') escaped = op === 'SHLD' ? 0xa4 : 0xac;
        else opcode = /CL/.test(form) ? 0xd2 : /IMM/.test(form) ? 0xc0 : 0xd0;
    } else if (/^I386-MOV-/i.test(key)) {
        opcode = { RR:0x8a, RM:0x8a, MR:0x88, RI:0xb0, MI:0xc6, 'MOFFS-R':0xa0,
            'MOFFS-W':0xa2, 'SREG-LOAD':0x8e, 'SREG-STORE':0x8c, LEA:0x8d, LDS:0xc5, LES:0xc4 }[form] ?? null;
        escaped = { MOVSX:0xbe, MOVZX:0xb6, LFS:0xb4, LGS:0xb5, LSS:0xb2 }[form] ?? null;
        if (/^(R32-CR|CR|R32-DR|DR|R32-TR|TR)/.test(form)) {
            escaped = /CR/.test(form) ? (/^R/.test(form) ? 0x20 : 0x22) :
                /DR/.test(form) ? (/^R/.test(form) ? 0x21 : 0x23) : /^R/.test(form) ? 0x24 : 0x26;
            modrm = /CR2/.test(form) ? 0xd0 : /CR3/.test(form) ? 0xd8 : /DR6|TR6/.test(form) ? 0xf0 : 0xc0;
        } else if (['RM','MR','MI','LEA','LDS','LES','LFS','LGS','LSS','SREG-STORE'].includes(form)) modrm = 0;
    } else if (/^I386-(CALL|JMP|RET|IRET|INT|INTO)/i.test(key)) {
        if (/^I386-CALL/i.test(key)) {
            opcode = /NEAR-R/.test(route) ? 0xff : /M$/.test(route) ? 0xff : /NEAR/.test(route) ? 0xe8 : 0x9a;
            if (!/NEAR-R/.test(route) && /M$/.test(route)) modrm = 0x18;
        } else if (/^I386-JMP/i.test(key)) {
            opcode = /NEAR-R/.test(route) || /M$/.test(route) ? 0xff : /NEAR/.test(route) ? 0xe9 : 0xea;
            if (/NEAR-R/.test(route)) modrm = 0xe0;
            else if (/M$/.test(route)) modrm = 0x28;
        } else if (/^I386-RET/i.test(key)) {
            opcode = /NEAR/.test(route) ? (/IMM/.test(route) ? 0xc2 : 0xc3) : /IMM/.test(route) ? 0xca : 0xcb;
        } else opcode = /^I386-IRET/i.test(key) ? 0xcf : /INT3/i.test(key) ? 0xcc : /INT-IMM/i.test(key) ? 0xcd : 0xce;
    } else if (/^I386-(IN|OUT)-/i.test(key)) {
        opcode = op === 'IN' ? (axes.port?.toUpperCase() === 'IMM' ? 0xe4 : 0xec) : axes.port?.toUpperCase() === 'IMM' ? 0xe6 : 0xee;
    } else if (/^I386-(ESC|WAIT|HLT|XLAT)/i.test(key)) {
        opcode = { ESC:0xd8, WAIT:0x9b, HLT:0xf4, XLAT:0xd7 }[key.split('-')[1].toUpperCase()];
    } else if (/^I386-ARPL/i.test(key)) {
        opcode = 0x63; modrm = form === 'R' ? 0xc0 : 0;
    } else if (/^I386-BOUND/i.test(key)) {
        opcode = 0x62; modrm = 0;
    } else if (/^I386-(BSF|BSR)-/i.test(key)) {
        escaped = op === 'BSF' ? 0xbc : 0xbd; modrm = /^R/.test(form) ? 0xc0 : 0;
    } else if (/^I386-(BT|BTC|BTR|BTS)-/i.test(key)) {
        escaped = { BT:0xa3, BTC:0xbb, BTR:0xb3, BTS:0xab }[op];
        modrm = /^R/.test(form) ? 0xc0 : 0;
        if (/I/.test(form)) { escaped = 0xba; modrm = { BT:0x20, BTC:0x38, BTR:0x30, BTS:0x28 }[op]; }
    } else if (/^I386-(STRING|REP)-/i.test(key)) {
        ({opcode, modrm} = recipe186(key.replace(/^I386-/i, 'I186-'), {...axes, width:axes.width?.toUpperCase() === 'B' ? 'B' : 'W'}));
    } else if (/^I386-SYSTEM-/i.test(key)) {
        const system = systemRecipe(op ?? key.split('-')[2].toUpperCase(), /-R/i.test(key));
        escaped = system.escape; modrm = system.modrm;
    } else if (/^I386-STACK-/i.test(key)) {
        const operation = { PUSHAD:'PUSHA', POPAD:'POPA', PUSHFD:'PUSHF', POPFD:'POPF',
            'PUSH-SREG':'PUSH-SEG', 'POP-SREG':'POP-SEG-REAL' }[form] ?? form;
        if (/^ENTER-/.test(operation)) opcode = 0xc8;
        else ({opcode, modrm} = recipe286('I286-STACK-' + operation, {op:operation}));
    } else if (/^I386-JCC-/i.test(key)) {
        opcode = 0x70;
    } else if (/^I386-SETCC-/i.test(key)) {
        escaped = 0x90; modrm = form === 'R8' ? 0xc0 : 0;
    }
    check(opcode != null || escaped != null, `No decoder recipe for ${key}`);
    return {opcode, modrm, escaped};
}

function verify(profile, manifest, inventory, ledger) {
    const is386 = profile === '80386DX';
    check(['80286', '80386DX'].includes(profile), 'Expected profile 80286 or 80386DX');
    check(manifest.profile === profile && inventory.lexeme_primary_opcode_count === (is386 ? 253 : 249) &&
        inventory.lexeme_opcode_modrm_candidates === (is386 ? 63021 : 61803), `Unexpected ${profile} denominator`);
    const locator = is386 ? /I386DX-PRM-1990/i : /I286-PRM-/i;
    check(ledger.split(/\r?\n/).filter(line => /^\| /.test(line) && locator.test(line)).length >= (is386 ? 20 : 19), 'S1 manual locators incomplete');
    if (!is386) check(/I286-PRM-1985, Chapter 8, printed p. 8-109/i.test(ledger) && /M5:T435:S1:80286-FORM-LEDGER:OK/i.test(ledger), 'S1 XLAT/manual-coverage evidence missing');
    const base = [];
    for (const template of manifest.base_templates) {
        for (const expanded of expand(template)) {
            if (!is386) check(present(template.source_rule), `Missing source rule for ${expanded.key_id}`);
            const encoding = (is386 ? recipe386 : recipe286)(expanded.key_id, expanded.axes);
            const escaped = is386 ? encoding.escaped : encoding.escape;
            const masks = escaped == null ? inventory.accepted_modrm_masks : inventory.accepted_0f_modrm_masks;
            const opcode = escaped ?? encoding.opcode;
            const mask = lookup(masks, opcode.toString(16).padStart(2, '0')) || '';
            const offset = Math.floor(encoding.modrm / 8) * 2;
            check((is386 || mask.length === 64) && /^[0-9a-f]{2}$/i.test(mask.slice(offset, offset + 2)) &&
                (Number.parseInt(mask.slice(offset, offset + 2), 16) & (1 << (encoding.modrm % 8))) !== 0,
            `Decoder rejects recipe ${expanded.key_id}`);
            base.push({...expanded, status:template.status, source_rule:template.source_rule, route:template.route});
        }
    }
    const canonical = new Map(base.map(record => [lower(record.key_id), record]));
    check(base.length === (is386 ? 451 : 286) && canonical.size === base.length, 'Base key mismatch');
    const primary = is386 ? Object.keys(inventory.accepted_modrm_masks) : inventory.lexeme_primary_opcodes;
    for (const text of primary) {
        const value = Number.parseInt(text, 16);
        const prefixes = is386 ? ['26','2E','36','3E','64','65','66','67','F0','F2','F3','0F'] : ['26','2E','36','3E','F2','F3','0F'];
        if (prefixes.includes(text.toUpperCase()) || (value >= 0xd8 && value <= 0xdf)) continue;
        check(value <= 0x63 || (value >= 0x68 && value <= 0xd5) || value === 0xd7 ||
            (value >= 0xe0 && value <= 0xef) || (value >= 0xf4 && value <= 0xff), `Unpartitioned primary opcode ${text}`);
    }
    if (is386) {
        const expected = ['00','01','02','03','06','20','21','22','23','24','26','80','81','82','83','84','85','86','87','88','89','8A','8B','8C','8D','8E','8F','90','91','92','93','94','95','96','97','98','99','9A','9B','9C','9D','9E','9F','A0','A1','A3','A4','A5','A8','A9','AB','AC','AD','AF','B2','B3','B4','B5','B6','B7','BA','BB','BC','BD','BE','BF'];
        const actual = Object.keys(inventory.accepted_0f_modrm_masks).map(lower).sort();
        check(JSON.stringify(actual) === JSON.stringify(expected.map(lower).sort()), '0F decoder family partition drifted');
    }
    const sets = is386 ? manifest.context_key_sets : [...manifest.context_key_sets || [], ...manifest.combination_context_sets || []];
    for (const set of sets) {
        if (!is386) for (const field of ['id_suffix','base_selector','source_rule','route','status','batch','test']) check(present(set[field]), `Context missing ${field}`);
        let suffixes = [set.id_suffix];
        for (const axis of is386 ? ['phase', 'kind'] : ['phase', 'bytes']) {
            if (set[axis] != null) suffixes = set[axis].map(value => set.id_suffix.split(`{${axis}}`).join(String(value)));
        }
        const selector = new RegExp(set.base_selector);
        for (const record of base) {
            if (!selector.test(record.key_id)) continue;
            for (const suffix of suffixes) {
                const key = lower(`${record.key_id}-${suffix}`);
                if (!is386) check(!canonical.has(key), `Duplicate canonical key ${key}`);
                canonical.set(key, set);
            }
        }
    }
    check(canonical.size === (is386 ? 1413 : manifest.expected.base + manifest.expected.contexts + manifest.expected.combinations), 'Canonical key mismatch');
    if (!is386) for (const record of canonical.values()) check(present(record.status) && present(record.route), 'Incomplete canonical disposition');
    const count = records => {
        const counts = {'missing-test':0, 'missing-input':0, unallocated:0};
        for (const record of records) { const status = lower(record.status); counts[status] = (counts[status] || 0) + 1; }
        return counts;
    };
    const statuses = count(base), canonicalStatuses = count(canonical.values());
    check(statuses['missing-test'] === (is386 ? 258 : 239) && statuses['missing-input'] === (is386 ? 192 : 47) && statuses.unallocated === (is386 ? 1 : 0), 'Base status accounting drifted');
    if (is386) check(canonicalStatuses['missing-test'] === 339 && canonicalStatuses['missing-input'] === 1054 && canonicalStatuses.unallocated === 20, 'Canonical status accounting drifted');
    const prefix = is386 ? 'M5:T435:S8:I386' : 'M5:T435:S7:I286';
    const result = [
        `${prefix}-MANUAL-DECODER-PARTITION:OK:base=${base.length}:primary=${inventory.lexeme_primary_opcode_count}`,
        `${prefix}-DECODER-LEDGER-ZERO-DIFFERENCE:PASS:canonical=${canonical.size}`,
        `${prefix}-S2-CANONICAL-STATUS-RECONCILED:PASS:missing-test=${statuses['missing-test']}:missing-input=${statuses['missing-input']}:unallocated=${statuses.unallocated}`
    ];
    if (is386) result.push(`${prefix}-CANONICAL-STATUS-RECONCILED:PASS:missing-test=${canonicalStatuses['missing-test']}:missing-input=${canonicalStatuses['missing-input']}:unallocated=${canonicalStatuses.unallocated}`);
    return result;
}

module.exports = { recipe286, recipe386, verify };
if (require.main === module) {
    try {
        const [profile, ...args] = process.argv.slice(2);
        check(['80286', '80386DX'].includes(profile) && args.length <= 3,
            'Usage: node verify_protected_decoder_ledger.js <80286|80386DX> [manifest [inventory [ledger]]]');
        const cpu = profile === '80286' ? '80286' : '80386';
        const directory = 'docs/nxvm/etc/cpu-timing';
        const [manifest = path.join(directory, `t435-s2-${cpu}-timing-manifest.json`),
            inventory = path.join(directory, `t435-s${cpu === '80286' ? 7 : 8}-${cpu}-decoder-inventory.json`),
            ledger = path.join(directory, `t435-s1-${cpu}-ledger.md`)] = args;
        const json = file => JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
        console.log(verify(profile, json(manifest), json(inventory), fs.readFileSync(ledger, 'utf8')).join('\n'));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
