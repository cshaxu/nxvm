// Scan file scope in the existing repository pass. C preprocessing and
// link checks remain responsible for generated declarations and exact ABI.
'use strict';

const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');

function declarations(source, emit) {
    const text = source.replace(/\\\r?\n/g, ' ')
        .replace(/\/\*[\s\S]*?\*\/|\/\/[^\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'/g, ' ')
        .replace(/^\s*#\s*(\w+)(.*)$/gm, (_, directive, rest) => {
            if (directive === 'define') emit('macro', rest.trim().split(/\W/)[0]);
            return '';
        }).replace(/__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)/g, ' ');
    let depth = 0, head = '', enumeration = false, item = '';
    for (const token of text.split(/([{};])/)) {
        if (token === '{') {
            if (depth++ > 0) continue;
            const tag = head.match(/\b(struct|union|enum)\s*(\w+)?\s*$/);
            if (tag) {
                if (tag[2]) emit('tag', tag[2]);
                enumeration = tag[1] === 'enum';
            } else if (!head.includes('=')) {
                declaration(head, emit);
                head = '';
            }
        } else if (token === '}') {
            if (--depth === 0 && enumeration) {
                for (const match of item.matchAll(/(?:^|,)\s*([A-Za-z_]\w*)/g)) emit('enum', match[1]);
                item = '';
                enumeration = false;
            }
        } else if (depth) {
            if (enumeration) item += token;
        } else if (token === ';') {
            declaration(head, emit);
            head = '';
        } else head += token;
    }
}

function declaration(head, emit) {
    const left = head.split('=')[0].trim();
    const type = /\btypedef\b/.test(left);
    const pointer = left.match(/\(\s*\*\s*(\w+)\s*\)/);
    const fn = left.match(/^([\w\s*]+?\s|\w[\w\s]*\*)\s*(\w+)\s*\(/);
    const name = (type && pointer?.[1]) || fn?.[2] || pointer?.[1] || left.match(/[\s*](\w+)\s*(?:\[[^\]]*\]\s*)*$/)?.[1];
    if (name && !/^(struct|enum|union)\s+\w+$/.test(left))
        emit(type ? 'type' : fn ? 'function' : 'object', name);
}

// Repository probes retain their original namespace and exact linker bindings.
function packagePath(file) {
    return file.replace('test/integration/whp/', 'test/x86-core-whp/integration/')
        .replace('test/integration/exe-nxvm/', 'test/exe-nxvm/integration/')
        .replace('test/integration/pc/', 'test/ibmpc-machine/backend/integration/');
}

function violations(file, source, bindings) {
    const [root, owner] = packagePath(file).split('/');
    const migrated = ['ibmpc-machine', 'ibmpc-hardware', 'x86-core-base', 'x86-core-soft', 'x86-core-whp'].includes(owner) ||
        ['app-default', 'app-5160', 'app-5170', 'app-pc110', 'app-ob300', 'app-nes', 'app-raidenii', 'app-runos'].includes(owner);
    const path = migrated ? packagePath(file).split('/').slice(2, -1) : [];
    const prefix = file === 'src/exe-nxvm/nxvm_backend_interface.h' ? 'nxvm_backend_' :
        [owner, ...(root === 'test' ? ['test'] : []), ...path]
        .join('_').replaceAll('-', '_') + '_';
    const rows = [];
    const consumed = new Set();
    // Unwrap C linkage on migrated roots. Keep pending inventories stable.
    if (migrated)
        source = source.replace(/^\s*#ifdef\s+__cplusplus\s+(?:extern\s+"C"\s*\{|\})\s*#endif\b/gm, '');
    if (migrated) source = source.replace(/^\s*_Static_assert\s*\([^;]*;/gm, '');
    if (file === 'src/x86-core-soft/cpu/cpu_instructions.c') {
        for (const [, name] of source.matchAll(/^\s*X86_CORE_SOFT_CPU_DEFINE_(?:PORT|MEMORY)_STRING\s*\(\s*(\w+)/gm))
            if (!name.startsWith(prefix)) rows.push(file + ' function ' + name);
        // Separate complete file-scope handler invocations from the next declaration.
        source = source.replace(/^X86_CORE_SOFT_CPU_(?:DEFINE_(?:PORT|MEMORY)_STRING|CONDITIONS)\([^;{}]*?\)[ \t]*$/gm, ';');
    }
    declarations(source, (kind, name) => {
        if (kind === 'function' && name === 'main') return;
        const key = [file, kind, name].join(' ');
        if (bindings.delete(key) || (kind === 'macro' && consumed.has(key))) {
            consumed.add(key);
            return;
        }
        const expected = ['macro', 'enum'].includes(kind) ? prefix.toUpperCase() : prefix;
        if (!name.startsWith(expected)) rows.push(key);
    });
    return rows;
}

function fingerprint(rows) {
    return createHash('sha256').update(rows.sort().join('\n')).digest('hex');
}

function audit() {
    const baseline = require('./ownership.json');
    const bindings = new Set(baseline.bindings);
    const debt = new Map();
    return {
        check(file, source) {
            const [root, owner] = packagePath(file).split('/');
            if (!/^(src|test)\/(?:app-|exe-|ibmpc-machine|ibmpc-hardware|x86-core-)[^/]*\/.*\.[ch]$/.test(packagePath(file))) return;
            const key = root + '/' + owner;
            if (!debt.has(key)) debt.set(key, []);
            debt.get(key).push(...violations(file, source, bindings));
        },
        finish() {
            assert.equal(bindings.size, 0, 'Unused binding: ' + [...bindings].join(', '));
            const actual = {};
            for (const [key, rows] of [...debt].sort()) {
                if (rows.length) actual[key] = [rows.length, fingerprint(rows)];
            }
            for (const [key, rows] of debt) {
                if (actual[key]?.[1] !== baseline.pending[key]?.[1])
                    console.error(key, 'review ownership changes', rows.slice(0, 5));
            }
            assert.deepEqual(actual, baseline.pending, 'Unreviewed local declarations');
        }
    };
}

assert.equal(violations('src/ibmpc-machine/media/demo.h',
    '#ifdef __cplusplus\nextern "C" {\n#endif\ntypedef struct old old;\n#ifdef __cplusplus\n}\n#endif',
    new Set()).length, 1);
assert.deepEqual(violations('src/ibmpc-machine/media/demo.h',
    '_Static_assert(A + 1u == B, "size");\nint old;', new Set()),
    ['src/ibmpc-machine/media/demo.h object old']);
const productProbe = 'test/ibmpc-machine/backend/demo.c';
assert.equal(violations(productProbe, 'int ibmpc_machine_test_demo;', new Set()).length, 1);
assert.equal(violations(productProbe, 'int ibmpc_machine_test_backend_demo;', new Set()).length, 0);

assert.equal(violations('src/x86-core-soft/cpu/cpu_instructions.c',
    'X86_CORE_SOFT_CPU_DEFINE_PORT_STRING(INSB, transfer, 1)\nstatic void bad(void) {}', new Set()).length, 2);
const probe = 'test/app-demo/demo.c';
const sample = 'static int old(void) { int local = 1; return local; }';
assert.deepEqual(violations(probe, sample, new Set()), [probe + ' function old']);
assert.deepEqual(violations(probe, sample.replace('old', 'app_demo_test_check'), new Set()), []);
assert.deepEqual(violations(probe, sample, new Set([probe + ' function old'])), []);
assert.equal(violations(probe, sample, new Set([probe + ' object old'])).length, 1);
assert.equal(violations(probe, sample, new Set(['src/app-demo/demo.c function old'])).length, 1);
assert.equal(violations(probe, '#define BAD 1\ntypedef enum bad { FIRST, NEXT } old_t;\nextern int x;', new Set()).length, 6);
assert.equal(violations(probe, 'int app_demo_bad(void);', new Set()).length, 1);
assert.equal(violations(probe, '/* int bad(void); */ int main(void) {}', new Set()).length, 0);
assert.deepEqual(violations(probe, 'typedef lib_status (*callback)(int);', new Set()), [probe + ' type callback']);

// Validate the compiler's actual owner, including OBJECT libraries and
// independent profiles. App selector IDs remain independent of target names.
function verifyTarget(file, target) {
    const [, owner, ...tail] = file.split('/');
    const prefix = owner + '-test-';
    if (/^(exe-|app-)/.test(owner) && !target.startsWith(prefix))
        throw Error(file + ' compiled by foreign App target ' + target);
    if (!file.endsWith('_smoke.c')) return;
    const stem = tail.join('/').replace(/^unit\//, '').slice(0, -8).replace(/[/_]/g, '-');
    const expected = prefix + stem;
    if (target !== expected &&
        !(stem === 'integration-dos-nxvm-ega-planar-dos' && target === expected + '-rom-int10') &&
        !(stem === 'board-base-composition-cpu-fault-diagnostic' && target === expected + '-observable'))
        throw Error(file + ' expected ' + expected + ', found ' + target);
}

function verifyGraph(graph) {
    const path = require('node:path');
    const commands = JSON.parse(require('node:fs').readFileSync(path.join(graph, 'compile_commands.json'), 'utf8'));
    for (const { file, output } of commands) {
        const source = packagePath(path.relative(process.cwd(), file).replaceAll('\\', '/'));
        if (!/^test\/(?:app-|exe-|ibmpc-machine|ibmpc-hardware|x86-core-)/.test(source)) continue;
        const target = output.replaceAll('\\', '/').match(/\/CMakeFiles\/([^/]+)\.dir\//);
        if (!target) throw Error('Missing object target for ' + source);
        verifyTarget(source, target[1]);
    }
}

verifyTarget('test/app-demo/unit/core/io_smoke.c', 'app-demo-test-core-io');
assert.throws(() => verifyTarget('test/app-demo/helper.c', 'demo-helper'), /foreign/);
assert.throws(() => verifyTarget('test/ibmpc-machine/runtime/io_smoke.c', 'ibmpc-machine-test-io'), /expected/);
module.exports = { audit, violations, fingerprint, verifyGraph };
