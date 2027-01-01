'use strict';

// Inventory only. Ninja query and commands print edges without running them.
const fs = require('node:fs');
const path = require('node:path');
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');

const root = path.resolve(__dirname, '../..');
const gate = 'verify-current-specialized-gates';
const digest = bytes => createHash('sha256').update(bytes).digest('hex');

function ninja(dir, ...args) {
    return execFileSync('ninja', ['-C', dir, '-t', ...args], {
        windowsHide: true, encoding: 'utf8', maxBuffer: 16 * 1024 * 1024
    }).trimEnd().split(/\r?\n/);
}

// Resolve phony aliases once. Never descend through the custom command into
// its build dependencies, which may include the entire product graph.
function graph(width, forPair) {
    const dir = path.join(root, 'build/.ninja/gcc-' + width + '-release');
    const file = path.join(dir, 'build.ninja');
    const generated = fs.readFileSync(file, 'utf8');
    const edges = new Map([...generated.matchAll(
        /^build (CMakeFiles\/verify-[\w-]+) [^\n]*: CUSTOM_COMMAND[^\n]*\n  COMMAND = ([^\r\n]+)/gm
    )].map(m => [m[1], m[2]]));
    const visited = new Set();
    const actions = new Map();
    const prerequisites = new Set();
    let queue = [gate];
    while (queue.length) {
        const next = new Set();
        let node, edge;
        for (const line of ninja(dir, 'query', ...queue)) {
            if (/^\S.*:$/.test(line)) {
                node = line.slice(0, -1);
                visited.add(node);
                edge = undefined;
            } else if (line.startsWith('  input: ')) {
                edge = line.slice(9);
                if (edge === 'CUSTOM_COMMAND') actions.set(node, []);
                else if (edge !== 'phony') throw new Error('Unexpected edge ' + node);
            } else if (line === '  outputs:') {
                edge = undefined;
            } else if (edge && line.startsWith('    ')) {
                const input = line.trim().replace(/^\|+\s+/, '');
                if (edge === 'CUSTOM_COMMAND') actions.get(node).push(input);
                else if (/^(CMakeFiles\/)?verify-[\w-]+$/.test(input)) next.add(input);
                else if (node.startsWith('verify-') && node !== gate)
                    prerequisites.add('CMakeFiles/' + node);
                else throw new Error('Unexpected gate dependency ' + input);
            }
        }
        if (!queue.every(name => visited.has(name))) throw new Error('Incomplete query ' + width);
        // For paired diagnostics inspect the independent commands behind
        // the batch too. Normal inventory shows only actual aggregate work.
        if (forPair && next.has('verify-static-source-checks')) {
            const driver = fs.readFileSync(path.join(__dirname, 'verification_static.cmake'), 'utf8');
            for (const [, target] of driver.matchAll(/^nxvm_static_check\((verify-[\w-]+) \w+\)$/gm)) {
                if (next.has(target)) throw new Error('Duplicate aggregate check ' + target);
                next.add(target);
            }
        }
        queue = [...next].filter(name => !visited.has(name));
    }
    const names = [...actions.keys()].sort();
    if (!names.length) throw new Error('Empty graph ' + width);
    const commands = ninja(dir, 'commands', '-s', ...names);
    if (commands.length !== names.length || generated !== fs.readFileSync(file, 'utf8'))
        throw new Error('Incomplete or changed graph ' + width);
    const result = new Map();
    names.forEach((name, i) => {
        const cmd = commands[i];
        if (edges.get(name) !== cmd) throw new Error('Unverified Ninja command ' + name);
        const prefix = cmd.match(/^.*?cmd\.exe \/C "cd \/D (.+?) && (.+)"$/i);
        const local = prefix && path.resolve(prefix[1]) === dir;
        result.set(name, { command: local ? prefix[2] : null, hash: digest(cmd),
            dependent: prerequisites.has(name) || actions.get(name).length > 0 });
    });
    return result;
}

function localFile(relative) {
    const resolved = fs.realpathSync(path.resolve(root, relative));
    const key = path.relative(root, resolved).replaceAll('\\', '/');
    if (key === '..' || key.startsWith('../') || path.isAbsolute(key))
        throw new Error('Nonlocal input ' + key);
    if (!fs.statSync(resolved).isFile()) throw new Error('Expected file ' + key);
    return key;
}

function inspect(command) {
    const match = command.match(/^("[^"]+cmake\.exe"|[^"]+cmake\.exe) (.+) -P ([^"&|]+\.cmake)$/i);
    if (!match) return { group: 'unknown-command' };
    const file = localFile(match[3]);
    const source = fs.readFileSync(path.join(root, file), 'utf8');
    const row = { file, scriptSha256: digest(source) };
    // This pinned gate adds only the shared diagnostic macro to literal reads.
    if (file === 'cmake/nxvm/verify_dma_fdc_boundary.cmake' &&
        row.scriptSha256 === '49edcb80491898f98aaf4d2e3f600dc77ea2c6d51f5e8c7ccf24c886f02c8fba') {
        const inputs = [...source.matchAll(/^file\(READ "\$\{PROJECT_SOURCE_DIR\}\/([^"]+)"/gm)]
            .map(m => localFile(m[1]));
        inputs.push(localFile('src/lib/verify_diagnostic.cmake'));
        return { ...row, group: 'literal-review', inputs };
    }
    if (/^\s*(include|execute_process|find_program)\s*\(/im.test(source))
        return { ...row, group: 'nested' };
    if (/assets\/|states\/|\.ini\b/i.test(source)) return { ...row, group: 'live' };

    // Deliberately narrow lexical screen, not a general CMake parser.
    const args = match[2].match(/^-D(PROJECT_SOURCE_DIR|REPOSITORY_ROOT)(?::PATH)?=(.+)$/);
    const calls = [...source.matchAll(/^\s*(\w+)\s*\(/gm)].map(m => m[1]);
    const allowed = /^(if|else|endif|message|set|foreach|endforeach|file|list|string|math)$/;
    const reads = [...source.matchAll(/^\s*file\(\s*(?:READ|STRINGS)\s+"\$\{(\w+)\}\/([^"$]+)"/gm)];
    if (!args || path.resolve(args[2]) !== root || !calls.every(c => allowed.test(c)) ||
        /\b(?:IS_DIRECTORY|EXISTS|IS_SYMLINK|CACHE)\b|\$ENV\{/i.test(source) ||
        /\bCMAKE_\w+/.test(source) ||
        !reads.length || reads.length !== calls.filter(c => c === 'file').length ||
        reads.some(m => m[1] !== args[1])) return { ...row, group: 'indirect' };
    const inputs = [...new Set(reads.map(m => localFile(m[2])))].sort();
    if (inputs.some(p => !/^(src\/|test\/|cmake\/|CMakeLists\.txt$)/.test(p)))
        return { ...row, group: 'indirect' };
    return { ...row, group: 'literal-review', inputs };
}

function inventory(forPair = false) {
    const a = graph('x64', forPair), b = graph('x86', forPair);
    const rows = [], counts = {}, files = new Map();
    for (const name of [...new Set([...a.keys(), ...b.keys()])].sort()) {
        const left = a.get(name), right = b.get(name);
        const row = { target: name.replace(/^CMakeFiles\//, ''),
            x64: left?.hash, x86: right?.hash };
        if (!left || !right) row.group = 'single-width';
        else if (!left.command || !right.command) row.group = 'unknown-command';
        else if (left.command !== right.command) row.group = 'different-command';
        else if (left.dependent || right.dependent) row.group = 'dependent';
        else if (row.target === 'verify-static-source-checks') row.group = 'static-batch';
        else Object.assign(row, inspect(left.command));
        if (forPair && (row.file || row.group === 'static-batch')) row.command = left.command;
        for (const input of row.inputs || []) {
            if (!files.has(input)) files.set(input, digest(fs.readFileSync(path.join(root, input))));
        }
        counts[row.group] = (counts[row.group] || 0) + 1;
        rows.push(row);
    }
    return { diagnosticOnly: true, gate, counts, inputHashes: Object.fromEntries(files), rows };
}

module.exports = inventory;
if (require.main === module) {
    try {
        console.log(JSON.stringify(inventory(), null, 2));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
