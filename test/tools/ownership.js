// Scan file scope in the existing repository pass. C preprocessing and
// link checks remain responsible for generated declarations and exact ABI.
'use strict';

const assert = require('node:assert/strict');
const { cd, products } = require('../../cmake/Products.json');
const { component } = require('../../tools/shared/layers.js');
const components = [...cd, ...Object.keys(products).map(component)];
const policies = Object.fromEntries(components.map(name => [name, require('../' + name + '/ownership.json')]));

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

// The legacy integration suites retain their source namespaces.
function packagePath(file) {
    return file.replace('test/integration/whp/', 'test/x86-core-whp/integration/')
        .replace('test/integration/exe-nxvm/', 'test/exe-nxvm/integration/')
        .replace(/^test\/integration\/pc\/(desktop|diagnostic)\//, 'test/pc/$1/')
        .replace('test/integration/pc/', 'test/ibmpc-machine/backend/integration/');
}

function checked(root, owner) {
    return (root === 'src' || root === 'test') &&
        (/^(app-|exe-)/.test(owner) || owner === 'pc' || cd.includes(owner));
}

function audit() {
    const bindings = new Set(require('./ownership.json').bindings);
    for (const [owner, policy] of Object.entries(policies)) {
        for (const key of policy.bindings || []) {
            assert.equal(key.split('/')[1], owner, 'Foreign binding: ' + key);
            bindings.add(key);
        }
    }
    function check(file, source) {
        const [root, owner, ...path] = packagePath(file).split('/');
        if (!/\.[ch]$/.test(file) || !checked(root, owner)) return;
        path.pop();
        const namespace = owner.startsWith('exe-') ? [] : path;
        const prefix = file === 'src/exe-nxvm/nxvm_backend_interface.h' ? 'nxvm_backend_' :
            [owner, ...(root === 'test' ? ['test'] : []), ...namespace].join('_').replaceAll('-', '_') + '_';
        const consumed = new Set();
        const emit = (kind, name) => {
            if (kind === 'function' && name === 'main') return;
            const key = [file, kind, name].join(' ');
            if (bindings.delete(key) || (kind === 'macro' && consumed.has(key))) {
                consumed.add(key);
                return;
            }
            const expected = ['macro', 'enum'].includes(kind) ? prefix.toUpperCase() : prefix;
            if (!name.startsWith(expected)) throw Error('Expected ' + expected + ' prefix for ' + key);
        };
        if (!owner.startsWith('exe-'))
            source = source.replace(/^\s*#ifdef\s+__cplusplus\s+(?:extern\s+"C"\s*\{|\})\s*#endif\b/gm, '')
                .replace(/^\s*_Static_assert\s*\([^;]*;/gm, '');
        const macros = policies[owner]?.generators?.[file];
        if (macros) {
            const pattern = '^\\s*' + macros.stem + '(?:' + macros.functions.join('|') + ')\\s*\\(\\s*(\\w+)';
            for (const [, name] of source.matchAll(new RegExp(pattern, 'gm')))
                if (!name.startsWith(prefix)) throw Error('Foreign generated function ' + name);
            const names = [...macros.functions, ...macros.other].join('|');
            source = source.replace(new RegExp('^' + macros.stem + '(?:' + names + ')\\([^;{}]*?\\)[ \t]*$', 'gm'), ';');
        }
        declarations(source, emit);
    }
    function finish() {
        assert.equal(bindings.size, 0, 'Unused binding: ' + [...bindings].join(', '));
    }
    return { check, finish };
}

// Validate the compiler's actual owner, including OBJECT libraries and
// independent profiles. App selector IDs remain independent of target names.
function verifyTarget(file, target) {
    const [, owner, ...tail] = file.split('/');
    const prefix = owner + '-test-';
    if (/^(exe-|app-)/.test(owner) && !target.startsWith(prefix))
        throw Error(file + ' compiled by foreign App target ' + target);
    if (owner === 'pc') {
        assert.equal(target, require('./ownership.json').targets[file], 'Foreign PC fixture target: ' + file);
        return;
    }
    if (!file.endsWith('_smoke.c')) return;
    const stem = tail.join('/').replace(/^unit\//, '').slice(0, -8).replace(/[/_]/g, '-');
    const expected = prefix + stem;
    const suffix = policies[owner]?.targetSuffix?.[stem];
    if (target !== expected && !(suffix && target === expected + suffix))
        throw Error(file + ' expected ' + expected + ', found ' + target);
}

function verifyGraph(graph) {
    const path = require('node:path');
    const commands = JSON.parse(require('node:fs').readFileSync(path.join(graph, 'compile_commands.json'), 'utf8'));
    for (const { file, output } of commands) {
        const source = packagePath(path.relative(process.cwd(), file).replaceAll('\\', '/'));
        if (!source.startsWith('test/') || !checked('test', source.split('/')[1])) continue;
        const target = output.replaceAll('\\', '/').match(/\/CMakeFiles\/([^/]+)\.dir\//);
        if (!target) throw Error('Missing object target for ' + source);
        verifyTarget(source, target[1]);
    }
}

module.exports = { audit, policies, verifyGraph };
