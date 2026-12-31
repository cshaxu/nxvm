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
    case 'app-nes':
    case 'app-raidenii':
        return layer + '/' + (part === 'unit' ? sub : part);
    case 'ibmpc-machine':
    case 'ibmpc-hardware':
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
    'app-nes/product': ['core', 'machine'],
    'app-nes/machine': ['core'],
    'app-raidenii/product': ['core', 'machine'],
    'app-raidenii/machine': ['core'],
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

const isApp = owner => /^(app-|exe-)/.test(owner);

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
    if (file === 'src/exe-nxvm/nxvm_backend_interface.h' && target !== 'src/lib/types/scalar_interface.h')
        throw Error('non-scalar launch ABI dependency');
    if (from === to) return;
    if (!target.endsWith('_interface.h')) throw Error('private import');
    if (target === 'src/exe-nxvm/nxvm_backend_interface.h') {
        if (file === 'src/ibmpc-machine/backend/startup_interface.h' ||
            file === 'src/ibmpc-machine/backend/pc_interface.h' ||
            /^src\/app-[^/]+\/(?:product\/|main[.]c$)/.test(file) ||
            file === 'test/integration/exe-nxvm/backend.c') return;
        throw Error('launch ABI outside App composition');
    }
    if (target === 'src/exe-nxvm/nxvm_storage_interface.h' &&
        (file.startsWith('src/app-') || file === 'test/integration/exe-nxvm/backend.c')) return;
    if (file === 'src/ibmpc-machine/backend/pc_interface.h' &&
        !target.startsWith('src/ibmpc-machine/backend/') && !target.startsWith('src/lib/types/'))
        throw Error('PC launch outside composition');
    if (target === 'src/ibmpc-machine/backend/pc_interface.h' &&
        !/^src\/app-(?:default|5160|5170|ob300|pc110)\/main[.]c$/.test(file))
        throw Error('PC launch outside PC entry');
    if ((file === 'src/exe-nxvm/config.c' || file === 'test/ibmpc-machine/backend/setup/ini_fixture_interface.h') && target === 'src/lib/ini/ini_interface.h') return;
    if (file === 'test/app-nes/integration/native_host.c' &&
        target === 'src/exe-nxvm/product_interface.h') return;
    if (file === 'test/app-runos/integration/product/main.c' &&
        ['src/exe-nxvm/config_interface.h', 'src/exe-nxvm/product_interface.h'].includes(target)) return;
    if (from === 'exe-nxvm' &&
        !target.startsWith('src/lib/') && !target.startsWith('src/kvm/') && !target.startsWith('src/emulator/'))
        throw Error('host imports guest code');
    if (to === 'lib/ini' || to === 'emulator/snapshot') {
        if (target === 'src/emulator/snapshot/snapshot_interface.h' && from === 'app-nes/product') return;
        throw Error('unauthorized INI or snapshot');
    }
    if (from.startsWith('ibmpc-machine/') && from !== 'ibmpc-machine/backend' &&
        (to === 'ibmpc-machine/backend' || to === 'ibmpc-product')) throw Error('upward machine import');
    if (isApp(from) && isApp(to) &&
        from.split('/')[0] !== to.split('/')[0]) throw Error('foreign App');
    if (!isApp(from) && isApp(to)) throw Error('upward App import');
    // The guest driver consumes the Board wire protocol, never the device implementation.
    if (file === 'src/app-runos/addon/wddm/contract.h' &&
        target === 'src/app-runos/board/transfer_interface.h') return;
    if (!test && !isTest(file) && /^(app-(nes|raidenii|runos))\//.test(from) &&
        to.split('/')[0] === from.split('/')[0] &&
        !dependencies[from]?.includes(to.split('/')[1])) throw Error('upward import');
    if (target === 'src/x86-core-base/machine/runtime_interface.h' &&
        !['src/x86-core-soft/machine/machine.h', 'src/x86-core-whp/machine.c'].includes(file))
        throw Error('runtime access outside backend');
    if (target === 'src/x86-core-base/machine/transaction_interface.h' &&
        file !== 'src/x86-core-whp/management.c') throw Error('transaction access outside backend');
}

function check(files, file, source) {
    if (/^src\/(?:app-[^/]+|ibmpc-(?:machine|product))\//.test(file) &&
        /\b(?:emulator_product_run|emulator_product_definition|emulator_session_presentation_options|emulator_product_monitor_format_window_(?:status|titles)|emulator_product_monitor_provider_open|initial_full_screen|console_control|ini_path|lib_ini_next)\b|(?:->|\.)presentation\b|"(?:common|\[common\]|nxvm\.ini)"/.test(source))
        throw Error('Host presentation outside exe-nxvm: ' + file);
    if (file.startsWith('src/exe-nxvm/') && /(?:->|\.)handle_window_close\s*=[^=]/.test(source))
        throw Error('Window close belongs to products: ' + file);
    for (const [, raw] of includes(source)) {
        const match = /^(?:"([^"]+)"|<([^>]+)>)\s*$/.exec(raw);
        if (raw === 'VM_PRODUCT_BINDING_HEADER' &&
            file === 'test/app-5170/integration/ini_cmos_seed_smoke.c') {
            for (const app of ['default', '5160', '5170']) {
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
            if (match[2] && !name.startsWith('.') && !/^(src|test|app-|exe-|lib|emulator|x86-)/.test(name)) continue;
            if (file === 'src/app-runos/machine/gpu.c' && name === 'runos_shaders.h') continue;
            if (file === 'test/app-runos/integration/firmware/check.c' && name === 'memory_rom.h') continue;
            if (/^test\/ibmpc-hardware\/board-base\/qualification\/machine_(8086|80186|80286|80386)_timing_manifest_runner\.c$/.test(file) &&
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
const { packages } = require('../../tools/shared/owners.js');
const files = new Set(execFileSync('git', ['ls-files', '--cached', '--others', '--exclude-standard', '-z'],
    { encoding: 'utf8', maxBuffer: 16000000 }).split('\0').filter(file => /\.(c|h|c\.in)$/.test(file) && fs.existsSync(file)));
assert(files.has('src/x86-core-base/machine/runtime_interface.h'));
for (const file of files) {
    if (file.startsWith('test/') && file.includes('/integration/') && packages.includes(file.split('/')[1]))
        throw Error('Integration source in public package: ' + file);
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
assert.throws(() => verify('src/ibmpc-machine/runtime/fake.c',
    'src/x86-core-base/machine/runtime_interface.h'), /outside backend/);
assert.throws(() => verify('src/x86-core-soft/machine/machine.h',
    'src/x86-core-base/machine/transaction_interface.h'), /outside backend/);

for (const target of ['src/ibmpc-machine/backend/ini_interface.h', 'src/ibmpc-product/entry_interface.h'])
    assert.throws(() => verify('src/ibmpc-machine/runtime/machine.c', target), /upward machine/);
verify('src/exe-nxvm/config.c', 'src/lib/ini/ini_interface.h');
verify('test/ibmpc-machine/backend/setup/ini_fixture_interface.h', 'src/lib/ini/ini_interface.h');
assert.throws(() => verify('src/exe-nxvm/nxvm_backend_interface.h',
    'src/ibmpc-machine/backend/ini_interface.h'), /non-scalar launch/);
assert.throws(() => verify('src/ibmpc-machine/backend/pc_interface.h',
    'src/ibmpc-hardware/chips/video/video_interface.h'), /PC launch outside/);
verify('src/app-default/main.c', 'src/ibmpc-machine/backend/pc_interface.h');
assert.throws(() => verify('src/app-nes/product/main.c',
    'src/ibmpc-machine/backend/pc_interface.h'), /PC launch outside/);
assert.throws(() => verify('src/lib/base/process.c',
    'src/exe-nxvm/nxvm_backend_interface.h'), /launch ABI outside/);
assert.throws(() => verify('src/app-runos/board/pci.c',
    'src/exe-nxvm/nxvm_backend_interface.h'), /launch ABI outside/);
verify('src/exe-nxvm/config_interface.h', 'src/exe-nxvm/nxvm_backend_interface.h');
verify('test/app-runos/integration/product/main.c', 'src/exe-nxvm/config_interface.h');
assert.throws(() => verify('src/app-runos/product/main.c',
    'src/exe-nxvm/config_interface.h'), /foreign App/);
for (const guest of ['app-default', 'x86-core-soft', 'ibmpc-product', 'ibmpc-hardware'])
    assert.throws(() => verify('src/exe-nxvm/main.c',
        'src/' + guest + '/probe_interface.h'), /host imports guest code/);
const wire = 'src/app-runos/addon/wddm/contract.h';
verify(wire, 'src/app-runos/board/transfer_interface.h');
assert.throws(() => verify(wire, 'src/app-runos/board/display_interface.h'), /upward import/);
assert.throws(() => verify('src/app-nes/product/composition.c', 'src/exe-nxvm/product_interface.h'), /foreign App/);
assert.throws(() => verify('test/app-nes/integration/native_console_smoke.c', 'src/exe-nxvm/config_interface.h'), /foreign App/);
for (const code of ['request->ini_path', 'settings.console_control', '"common"', 'emulator_product_run(p)'])
    assert.throws(() => check(files, 'src/app-nes/product/config.c', code), /Host presentation/);
assert.throws(() => check(files, 'src/exe-nxvm/product.c', 'command.handle_window_close = close;'),
    /Window close belongs to products/);
assert.throws(() => check(files, wire, '#include "runos_shaders.h"'), /unknown include/);
for (const app of ['app-runos', 'app-nes', 'app-raidenii'])
    assert.throws(() => verify('src/' + app + '/product/config.c',
        'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
for (const layer of ['machine', 'board', 'firmware', 'storage'])
    assert.throws(() => verify('src/app-runos/' + layer + '/bad.c',
        'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/ibmpc-machine/backend/ini.c',
    'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/ibmpc-machine/runtime/machine.c',
    'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/ibmpc-machine/backend/ini.c',
    'src/emulator/snapshot/snapshot_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/ibmpc-product/command.c',
    'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/app-runos/product/config.c',
    'src/emulator/snapshot/snapshot_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/lib/ini/ini.c',
    'src/app-nes/product/command_interface.h'), /upward App import/);
const probe = 'src/app-nes/core/probe_interface.h';
const headers = new Set(['src/app-nes/machine/driver_interface.h', 'test/setup/console_process_interface.h',
    'src/app-nes/machine/driver.h', 'src/app-nes/machine/driver.c', 'src/lib/types/scalar_interface.h']);
check(headers, probe, '#include "lib/types/scalar_interface.h"');
for (const [line, expected] of [
    ['#include "machine/driver.c"', /implementation/],
    ['#include "machine/driver_interface.h"', /upward/],
    ['#inc\\\nlude/**/"machine/driver.h"', /private/],
    ['#include <test/setup/console_process_interface.h>', /production/],
    ['#include HEADER', /computed/]
]) assert.throws(() => check(headers, probe, line), expected);
