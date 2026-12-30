// Node resolves the repository include graph and checks each owner pair.
'use strict';

const fs = require('node:fs');
const path = require('node:path').posix;
const { execFileSync } = require('node:child_process');
const assert = require('node:assert/strict');

function owner(file) {
    const [root, layer, part, sub] = file.split('/');
    if (layer === 'app-runos')
        return 'app-runos/' + (part === 'integration' ? part + '/' + sub : part);
    if (root === 'tools') return 'tools';
    switch (layer) {
    case 'app-mynes':
    case 'app-myraidenii':
        return layer + '/' + (part === 'unit' ? sub : part);
    case 'nxvm-machine':
    case 'nxvm-product':
    case 'nxvm-hardware':
        return layer + '/' + (part === 'chips' ? sub : part);
    case 'x86-core-soft':
    case 'kvm':
    case 'emulator':
    case 'x86-debug':
        return layer + '/' + part;
    case 'ibmpc-product':
        return layer;
    case 'lib':
        return layer + '/' + (part === 'audio' ? sub : part);
    default:
        return /^app-/.test(layer) && /^(integration|support|diagnostic|firmware)$/.test(part)
            ? layer + '/' + part : layer;
    }
}

function resolve(files, file, name) {
    // Lib configures os_* aliases from the selected platform declarations.
    const native = /^lib\/types\/os_(\w+_interface\.h)$/.exec(name);
    if (native) {
        const platform = file.includes('/linux/') ? 'linux' : 'win32';
        const header = 'src/lib/types/' + platform + '/' + native[1];
        return files.has(header) ? header : undefined;
    }
    const roots = [path.dirname(file), '.', 'src', 'test'];
    roots.push('src/' + file.split('/')[1], 'src/x86-core-base/machine');
    if (/^test\/app-runos\/addon\/wddm\/(allocation|mode|runtime|transfer)\.c$/.test(file))
        roots.push('src/app-runos/addon/wddm');
    for (const root of roots) {
        const candidate = path.join(root, name);
        if (files.has(candidate)) return candidate;
    }
}

function includes(source) {
    const flat = source.replace(/\\\r?\n/g, '').replace(/"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|\/\*[\s\S]*?\*\/|\/\/[^\n]*/g,
        part => part.startsWith('/') ? ' ' : part);
    return flat.matchAll(/^[ \t]*#[ \t]*include\b[ \t]*(.*)$/gm);
}

const dependencies = {
    'app-mynes/product': ['core', 'machine'],
    'app-mynes/machine': ['core'],
    'app-myraidenii/product': ['core', 'machine'],
    'app-myraidenii/machine': ['core'],
    'app-runos/product': ['machine', 'board', 'network'],
    'app-runos/machine': ['board', 'firmware'],
    'app-runos/firmware': ['board'],
    'app-runos/board': ['storage', 'network']
};

function isTest(file) {
    return file.startsWith('test/');
}

const hostFixtures = {
    'lib/console-broker/display': ['lib_console_broker_display', 'kvm_console_broker_display'],
    'lib/window/desktop': ['kvm_frontend', 'kvm_window_modal'],
    'kvm/fixtures/window_frame': ['kvm_window_modal', 'kvm_window_retirement'],
    'kvm/window/retirement': ['kvm_window_retirement']
};

function verify(file, target) {
    if (file.startsWith('test/integration/shared/') && isTest(target)) {
        const allowed = Object.entries(hostFixtures).some(([fixture, consumers]) =>
            target === 'test/' + fixture + '_interface.h' &&
            consumers.some(name => file === 'test/integration/shared/' + name + '_smoke.c'));
        if (!allowed) throw Error('foreign host fixture');
        return;
    }
    const from = owner(file);
    const to = owner(target);
    const test = isTest(target);
    if (test && !isTest(file)) throw Error('production uses test code');
    // Owner-local unit probes may compile the implementation with fault injection.
    if (from === to && file.startsWith('test/') && file.endsWith('.c') &&
        !file.includes('/integration/') && (target.startsWith('src/') || target.startsWith('test/'))) return;
    if (!target.endsWith('.h')) throw Error('implementation import');
    if (from === to) return;
    if (!target.endsWith('_interface.h')) throw Error('private import');
    if (file === 'src/nxvm_backend_interface.h' && target !== 'src/lib/types/scalar_interface.h')
        throw Error('non-scalar launch ABI dependency');
    if (file === 'src/nxvm_pc_backend_interface.h' && target !== 'src/nxvm_backend_interface.h' &&
        !target.startsWith('src/nxvm-product/composition/') && !target.startsWith('src/lib/types/'))
        throw Error('PC launch outside composition');
    if (target === 'src/nxvm_backend_interface.h' &&
        file !== 'src/nxvm_pc_backend_interface.h' &&
        !/^src\/app-[^/]+\/(?:product\/|main[.]c$)/.test(file) &&
        file !== 'src/app-host/config_interface.h' && file !== 'test/app-host/integration/backend.c')
        throw Error('launch ABI outside App composition');
    if (target === 'src/nxvm_pc_backend_interface.h' &&
        !/^src\/app-(?:nxvm|my5160|my5170|myob300|mypc110)\/main[.]c$/.test(file))
        throw Error('PC launch outside PC entry');
    if ((file === 'src/app-host/config.c' || file === 'test/nxvm-product/setup/ini_fixture_interface.h') && target === 'src/lib/ini/ini_interface.h') return;
    if (file === 'test/app-runos/integration/product/main.c' &&
        target === 'src/app-host/config_interface.h') return;
    if (from === 'app-host' && target !== 'src/nxvm_backend_interface.h' &&
        !target.startsWith('src/lib/') && !target.startsWith('src/kvm/') && !target.startsWith('src/emulator/'))
        throw Error('host imports guest code');
    if (to === 'lib/ini' || to === 'emulator/snapshot') {
        if (target === 'src/emulator/snapshot/snapshot_interface.h' && from === 'app-mynes/product') return;
        throw Error('unauthorized INI or snapshot');
    }
    if (from.startsWith('app-') && to.startsWith('app-') &&
        from.split('/')[0] !== to.split('/')[0]) throw Error('foreign App');
    if (!from.startsWith('app-') && to.startsWith('app-')) throw Error('upward App import');
    // The guest driver consumes the Board wire protocol, never the device implementation.
    if (file === 'src/app-runos/addon/wddm/contract.h' &&
        target === 'src/app-runos/board/transfer_interface.h') return;
    if (!test && !isTest(file) && /^(app-my(nes|raidenii)|app-runos)\//.test(from) &&
        to.split('/')[0] === from.split('/')[0] &&
        !dependencies[from]?.includes(to.split('/')[1])) throw Error('upward import');
    if (target === 'src/x86-core-base/machine/runtime_interface.h' &&
        !['src/x86-core-soft/machine/machine.h', 'src/x86-core-whp/machine.c'].includes(file))
        throw Error('runtime access outside backend');
    if (target === 'src/x86-core-base/machine/transaction_interface.h' &&
        file !== 'src/x86-core-whp/management.c') throw Error('transaction access outside backend');
}

function check(files, file, source) {
    for (const [, raw] of includes(source)) {
        const match = /^(?:"([^"]+)"|<([^>]+)>)\s*$/.exec(raw);
        if (raw === 'VM_PRODUCT_BINDING_HEADER' &&
            file === 'test/app-my5170/integration/ini_cmos_seed_smoke.c') {
            for (const app of ['nxvm', 'my5160', 'my5170']) {
                const dir = 'src/app-' + app;
                const binding = 'app-' + app + '/product_binding_interface.h';
                assert(fs.readFileSync(dir + '/CMakeLists.txt', 'utf8').includes('set(NXVM_PRODUCT_BINDING_HEADER ' + binding + ')'));
                assert(files.has('src/' + binding));
            }
            continue;
        }
        if (!match) throw Error('computed include ' + raw);
        const name = match[1] || match[2];
        if (name.includes('\\')) throw Error('backslash include ' + name);
        const target = resolve(files, file, name);
        if (!target) {
            if (match[2] && !name.startsWith('.') && !/^(src|test|app-|lib|emulator|x86-)/.test(name)) continue;
            if (file === 'src/app-runos/machine/gpu.c' && name === 'runos_shaders.h') continue;
            if (file === 'test/app-runos/integration/firmware/check.c' && name === 'memory_rom.h') continue;
            if (/^test\/nxvm-hardware\/board-base\/qualification\/machine_(8086|80186|80286|80386)_timing_manifest_runner\.c$/.test(file) &&
                name === 'cpu_timing_manifest_metadata_catalog.inc') continue;
            throw Error('unknown include ' + name);
        }
        try {
            verify(file, target);
        } catch (error) {
            throw Error(target + ' ' + error.message);
        }
    }
}

const ownership = require('./ownership.js').audit();
const files = new Set(execFileSync('git', ['ls-files', '--cached', '--others', '--exclude-standard', '-z'],
    { encoding: 'utf8', maxBuffer: 16000000 }).split('\0').filter(file => /\.(c|h|c\.in)$/.test(file) && fs.existsSync(file)));
assert(files.has('src/x86-core-base/machine/runtime_interface.h'));
for (const file of files) {
    if (file === 'test/lib/fixtures/forbidden_relative_include.c.in' ||
        file === 'test/kvm/fixtures/old_identifier.c.in') {
        assert.throws(() => check(files, file, fs.readFileSync(file, 'utf8')), /unknown include/);
        continue;
    }
    try {
        const source = fs.readFileSync(file, 'utf8');
        ownership.check(file, source);
        check(files, file, source);
    } catch (error) {
        console.error(file, error.message);
        process.exitCode = 1;
    }
}

assert.throws(() => verify('test/integration/shared/kvm_frontend_smoke.c',
    'test/kvm/window/retirement_interface.h'), /foreign host fixture/);
ownership.finish();
if (process.argv[2]) require('./ownership.js').verifyGraph(process.argv[2]);
assert.throws(() => verify('src/nxvm-machine/runtime/fake.c',
    'src/x86-core-base/machine/runtime_interface.h'), /outside backend/);
assert.throws(() => verify('src/x86-core-soft/machine/machine.h',
    'src/x86-core-base/machine/transaction_interface.h'), /outside backend/);

verify('src/app-host/config.c', 'src/lib/ini/ini_interface.h');
verify('test/nxvm-product/setup/ini_fixture_interface.h', 'src/lib/ini/ini_interface.h');
assert.throws(() => verify('src/nxvm_backend_interface.h',
    'src/nxvm-product/composition/ini_interface.h'), /non-scalar launch/);
assert.throws(() => verify('src/nxvm_pc_backend_interface.h',
    'src/nxvm-hardware/chips/video/video_interface.h'), /PC launch outside/);
verify('src/app-nxvm/main.c', 'src/nxvm_pc_backend_interface.h');
assert.throws(() => verify('src/app-mynes/product/main.c',
    'src/nxvm_pc_backend_interface.h'), /PC launch outside/);
assert.throws(() => verify('src/lib/base/process.c',
    'src/nxvm_backend_interface.h'), /launch ABI outside/);
assert.throws(() => verify('src/app-runos/board/pci.c',
    'src/nxvm_backend_interface.h'), /launch ABI outside/);
verify('src/app-host/config_interface.h', 'src/nxvm_backend_interface.h');
verify('test/app-runos/integration/product/main.c', 'src/app-host/config_interface.h');
assert.throws(() => verify('src/app-runos/product/main.c',
    'src/app-host/config_interface.h'), /foreign App/);
for (const guest of ['app-nxvm', 'x86-core-soft', 'ibmpc-product', 'nxvm-hardware'])
    assert.throws(() => verify('src/app-host/main.c',
        'src/' + guest + '/probe_interface.h'), /host imports guest code/);
const wire = 'src/app-runos/addon/wddm/contract.h';
verify(wire, 'src/app-runos/board/transfer_interface.h');
assert.throws(() => verify(wire, 'src/app-runos/board/display_interface.h'), /upward import/);
assert.throws(() => check(files, wire, '#include "runos_shaders.h"'), /unknown include/);
for (const app of ['app-runos', 'app-mynes', 'app-myraidenii'])
    assert.throws(() => verify('src/' + app + '/product/config.c',
        'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
for (const layer of ['machine', 'board', 'firmware', 'storage'])
    assert.throws(() => verify('src/app-runos/' + layer + '/bad.c',
        'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/nxvm-product/composition/ini.c',
    'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/nxvm-machine/runtime/machine.c',
    'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/nxvm-product/composition/ini.c',
    'src/emulator/snapshot/snapshot_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/ibmpc-product/command.c',
    'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/app-runos/product/config.c',
    'src/emulator/snapshot/snapshot_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/lib/ini/ini.c',
    'src/app-mynes/product/command_interface.h'), /upward App import/);
const probe = 'src/app-mynes/core/probe_interface.h';
const headers = new Set(['src/app-mynes/machine/driver_interface.h', 'test/setup/console_process_interface.h',
    'src/app-mynes/machine/driver.h', 'src/app-mynes/machine/driver.c', 'src/lib/types/scalar_interface.h']);
check(headers, probe, '#include "lib/types/scalar_interface.h"');
for (const [line, expected] of [
    ['#include "machine/driver.c"', /implementation/],
    ['#include "machine/driver_interface.h"', /upward/],
    ['#inc\\\nlude/**/"machine/driver.h"', /private/],
    ['#include <test/setup/console_process_interface.h>', /production/],
    ['#include HEADER', /computed/]
]) assert.throws(() => check(headers, probe, line), expected);
