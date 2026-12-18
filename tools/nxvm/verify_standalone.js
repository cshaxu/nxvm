'use strict';

// Collect live CTest plans after independent builds. Each CTest process owns
// its Testing directory. Never split an execution or rewrite a test command.
const fs = require('node:fs');
const path = require('node:path');
const { execFile } = require('node:child_process');
const { promisify } = require('node:util');
const { inventory } = require('./verify_windows.js');
const { registrations, underBuild } = require('./verification_audit.js');

function merge(parts, expected) {
    const blocks = new Map();
    for (const [offset, log] of parts.entries()) {
        const names = inventory(log);
        const rows = log.split('\n\n');
        const header = rows.shift();
        if (!header.endsWith('Added 0 tests to meet fixture requirements') ||
            rows.pop() !== 'Total Tests: ' + names.length + '\n' || rows.length !== names.length)
            throw new Error('Unexpected CTest plan format or fixture dependency');
        for (const [i, row] of rows.entries()) {
            const id = offset + 1 + i * parts.length;
            const lines = row.split('\n');
            if (lines.length !== 4 || !lines[0].startsWith(id + ': Test command: ') ||
                !lines[0].split('Test command: ')[1] ||
                !lines[1].startsWith(id + ': Working Directory: ') ||
                !lines[2].startsWith('Labels: ') ||
                !lines[3].endsWith('#' + id + ': ' + names[i]) || names[i] !== expected[id - 1])
                throw new Error('Standalone registration mismatch at ' + id);
            blocks.set(id, row);
        }
    }
    if (blocks.size !== expected.length) throw new Error('Incomplete standalone inventory');
    return expected.map((_, i) => blocks.get(i + 1)).join('\n\n') +
        '\n\nTotal Tests: ' + expected.length + '\n';
}

async function collect(dir, tree, count = 3) {
    const { ctest } = require('../shared/cmake.js');
    const start = performance.now();
    const root = underBuild(tree).replaceAll('\\', '/');
    const expected = [...registrations(root).keys()];
    fs.mkdirSync(dir);
    async function part(offset) {
        const cwd = path.join(dir, String(offset + 1));
        fs.mkdirSync(cwd);
        fs.writeFileSync(path.join(cwd, 'CTestTestfile.cmake'), 'subdirs([=[' + root + ']=])\n');
        const args = ['--test-dir', cwd, '-N', '-V', '-I', (offset + 1) + ',,' + count];
        const timeout = Math.floor(60000 - (performance.now() - start));
        if (timeout <= 0) throw new Error('Standalone inventory deadline expired');
        let result;
        try {
            result = await promisify(execFile)(ctest, args, { windowsHide: true, timeout });
            return result.stdout;
        } catch (error) {
            result = error;
            throw error;
        } finally {
            fs.writeFileSync(path.join(cwd, 'plan.log'), result.stdout + result.stderr);
        }
    }
    const parts = await Promise.allSettled(Array.from({ length: count }, (_, i) => part(i)));
    for (const part of parts) if (part.status === 'rejected') throw part.reason;
    const plan = merge(parts.map(part => part.value), expected);
    if (performance.now() - start > 60000) throw new Error('Standalone inventory deadline expired');
    return plan;
}

async function main([width, receipt, option, ...extra]) {
    if (!['x64', 'x86'].includes(width) || !receipt || !/^[a-z][a-z0-9-]*$/.test(receipt) ||
        (option !== undefined && option !== '--serial') || extra.length)
        throw new Error('Expected x64|x86 new-build-subdirectory [--serial]');
    const dir = path.join('build', receipt);
    const tree = 'build/.ninja/standalone-' + width + '-test-x86-nxvm';
    const plan = await collect(dir, tree, option ? 1 : 3);
    fs.writeFileSync(path.join(dir, 'plan.log'), plan, { flag: 'wx' });
    console.log(width, inventory(plan).length, 'standalone x86-nxvm cases');
}

module.exports = { collect, merge };
if (require.main === module) main(process.argv.slice(2)).catch(error => {
    console.error(error.message);
    process.exitCode = 1;
});
