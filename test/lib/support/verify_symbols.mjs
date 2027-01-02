import { checkPortable } from './verify_platform.mjs';
import { readFileSync, readdirSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

// C splices physical lines before replacing comments with whitespace.
// Preserve quoted tokens, including escaped quotes and comment-like text.
export function logicalSource(text) {
    return text.replace(/\\\r?\n/g, '').replace(
        /"(?:\\.|[^"\\\r\n])*"|'(?:\\.|[^'\\\r\n])*'|\/\/[^\r\n]*|\/\*[\s\S]*?\*\//g,
        token => token.startsWith('/') ? ' ' : token);
}

// Read file-scope declarations only. Skip bodies, fields and initializers,
// including commas inside calls, arrays and compound literals.
function symbols(text, visit) {
    const code = text.replace(/^[ \t]*#(.*)$/gm, (_, line) => {
        const name = line.match(/^\s*define\s+([a-zA-Z_]\w*)(?:\([^)]*\))?\s*(\w*)/);
        if (name) visit(name[1], 'macro', false, false, name[2]);
        return '';
    });
    let head = '', depth = 0, parens = 0, members;
    for (const token of code.match(/\w+|[^\s]/g) ?? []) {
        if (depth) {
            if (token === '{') depth++;
            if (token === '}' && !--depth) {
                if (members) for (const item of members.split(',')) visit(item.trim().split(' ')[0], 'enum');
                if (head.endsWith(') ') && !head.includes('=')) {
                    declaration(head, visit, true);
                    head = '';
                }
            } else if (members !== undefined && depth === 1) members += token + ' ';
        } else if (token === '{') {
            depth++;
            members = /\benum( \w+)? $/.test(head) ? '' : undefined;
            const tag = head.match(/\b(?:struct|enum|union) (\w+) $/);
            if (tag) {
                visit(tag[1], 'tag');
                if (head === tag[0]) head = '';
            }
        } else if (token === ';') {
            declaration(head, visit);
            head = '';
        } else {
            if (token === '(' || token === '[') parens++;
            if (token === ')' || token === ']') parens--;
            if (token !== ',' || !parens) head += token + ' ';
        }
    }
}

function declaration(head, visit, definition = false) {
    const forward = head.match(/^(?:struct|union|enum) (\w+) $/);
    if (forward) return visit(forward[1], 'forward');
    const local = head.startsWith('static ');
    const alias = head.startsWith('typedef ');
    const tag = head.match(/^typedef (?:struct|union|enum) (\w+) \w+ $/);
    if (tag) visit(tag[1], 'tag');
    for (const item of head.split(',')) {
        const decl = item.split('=')[0].trim();
        const callback = decl.match(/^[^(]*\( \* (\w+)(?: \[ [^\]]*\])? \)/);
        const name = callback?.[1] ?? decl.split(/[([]/)[0].trim().match(/\w+$/)?.[0];
        if (!name || name === '_Static_assert' || /^(?:struct|enum|union)(?: \w+)?$/.test(decl)) continue;
        const fn = !callback && decl.includes('(');
        visit(name, alias ? 'type' : fn ? 'function' : 'object', local, definition);
    }
}

function replacesBinding(bindings, name, kind, local, linux) {
    // A POSIX substitute may implement a platform macro as a function or object.
    if (linux && name.startsWith('lib_linux_')) {
        if (kind === 'type') return bindings.get(kind)?.has(name);
        if (kind === 'function' || kind === 'object') return bindings.get('macro')?.has(name);
    }
    if (local) return false;
    return (kind === 'function' && name === 'main') ||
        (['tag', 'function', 'macro'].includes(kind) && bindings.get(kind)?.has(name)) ||
        (kind === 'macro' && bindings.get('function')?.has(name));
}

export function checkNames(files, { legacy, allow, observes, product = false } = {}) {
    const bindings = new Map();
    const fixtures = new Set();
    const imports = new Map();
    for (const tree of ['src', 'test']) {
        const test = tree === 'test';
        for (const [file, { code: source }] of files) {
            if (!file.startsWith(tree + '/')) continue;
            const dir = dirname(file).slice(tree.length + 1).replace(/[-/]/g, '_');
            const linux = file.includes('/linux/');
            const abi = dir.replace(/_(linux|win32)$/, '');
            symbols(source, (name, kind, local, definition, replacement) => {
                if (!name) return;
                if (allow?.(file, name, kind, local, definition)) return;
                if (!product && !test && file.endsWith('.h')) {
                    if (!bindings.has(kind)) bindings.set(kind, new Map());
                    bindings.get(kind).set(name, abi);
                }
                if (legacy?.test(file)) return;
                if (kind === 'macro' && linux &&
                    (name === '_POSIX_C_SOURCE' || name === '_DEFAULT_SOURCE' || name === '_GNU_SOURCE')) return;
                if (!product && test && replacesBinding(bindings, name, kind, local, linux)) {
                    const provider = bindings.get('function')?.get(name);
                    if (provider && provider !== abi &&
                        (definition || (kind === 'macro' && !observes?.(file, name, replacement))))
                        throw Error('Foreign implementation: ' + file + ' -> ' + name);
                    return;
                }
                if (!product && test && definition && !local) fixtures.add(name);
                const prefix = (local ? dir : abi) + (test ? '_test' : '');
                const lower = name.toLowerCase();
                const constant = kind === 'macro' || kind === 'enum' ||
                    (product && kind === 'function' && !definition && name === name.toUpperCase());
                if (name === (constant ? name.toUpperCase() : lower)) {
                    if (lower === prefix || lower.startsWith(prefix + '_')) return;
                    if (test && !local && lower.startsWith(dir + '_test_')) return;
                }
                const message = 'Symbol ownership: ' + file + ' -> ' + name + ' requires owner ' + prefix;
                // A shared fixture may also declare another owner's linked function.
                if (!product && test && !local && kind === 'function' && !definition) imports.set(name, message);
                else throw Error(message);
            });
        }
    }
    for (const [name, message] of imports) if (!fixtures.has(name)) throw Error(message);
}

export function packageSources(owner, trees = ['src', 'test']) {
    const root = fileURLToPath(new URL('../../../', import.meta.url));
    const outward = process.argv.slice(2);
    const files = new Map();
    for (const tree of trees) {
        const dir = join(root, tree, owner);
        for (const name of readdirSync(dir, { recursive: true })) {
            if (trees.length === 1 ? !name.endsWith('.h') : !/\.[ch]$/i.test(name)) continue;
            const file = tree + '/' + owner + '/' + name.replaceAll('\\', '/');
            const text = logicalSource(readFileSync(join(dir, name), 'latin1'));
            const code = text.replace(/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'/g, ' ');
            checkPortable(file, text, code, outward);
            files.set(file, { text, code });
        }
    }
    return files;
}
