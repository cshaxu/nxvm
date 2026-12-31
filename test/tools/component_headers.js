// Node resolves the repository include graph and checks each owner pair.
'use strict';

const fs = require('node:fs');
const path = require('node:path').posix;
const { execFileSync } = require('node:child_process');
const assert = require('node:assert/strict');

function owner(file) {
    const [root, layer, part, sub] = file.split('/');
    if (layer === 'dll-runos')
        return 'dll-runos/' + (part === 'integration' ? part + '/' + sub : part);
    if (root === 'tools') return 'tools';
    switch (layer) {
    case 'dll-nes':
    case 'dll-raidenii':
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
        return /^dll-/.test(layer) && /^(integration|support|diagnostic|firmware)$/.test(part)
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
    if (/^test\/dll-runos\/addon\/wddm\/(allocation|mode|runtime|transfer)\.c$/.test(file))
        roots.push('src/dll-runos/addon/wddm');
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
    'dll-nes/product': ['core', 'machine'],
    'dll-nes/machine': ['core'],
    'dll-raidenii/product': ['core', 'machine'],
    'dll-raidenii/machine': ['core'],
    'dll-runos/product': ['machine', 'board', 'network'],
    'dll-runos/machine': ['board', 'firmware'],
    'dll-runos/firmware': ['board'],
    'dll-runos/board': ['storage', 'network']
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

const isApp = owner => /^(dll-|exe-)/.test(owner);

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
    if (file === 'src/ibmpc-machine/backend/pc_interface.h' && target !== 'src/nxvm_backend_interface.h' &&
        !target.startsWith('src/ibmpc-machine/backend/') && !target.startsWith('src/lib/types/'))
        throw Error('PC launch outside composition');
    if (target === 'src/nxvm_backend_interface.h' &&
        file !== 'src/ibmpc-machine/backend/pc_interface.h' &&
        file !== 'src/ibmpc-machine/backend/startup_interface.h' &&
        file !== 'src/exe-nxvm/product_interface.h' &&
        !/^src\/dll-[^/]+\/(?:product\/|main[.]c$)/.test(file) &&
        file !== 'src/exe-nxvm/config_interface.h' && file !== 'test/exe-nxvm/integration/backend.c')
        throw Error('launch ABI outside App composition');
    if (target === 'src/ibmpc-machine/backend/pc_interface.h' &&
        !/^src\/dll-(?:nxvm|5160|5170|ob300|pc110)\/main[.]c$/.test(file))
        throw Error('PC launch outside PC entry');
    if ((file === 'src/exe-nxvm/config.c' || file === 'test/ibmpc-machine/backend/setup/ini_fixture_interface.h') && target === 'src/lib/ini/ini_interface.h') return;
    if (/^test\/dll-nes\/integration\/native_(console|window)_smoke[.]c$/.test(file) &&
        target === 'src/exe-nxvm/product_interface.h') return;
    if (file === 'test/dll-runos/integration/product/main.c' &&
        ['src/exe-nxvm/config_interface.h', 'src/exe-nxvm/product_interface.h'].includes(target)) return;
    if (from === 'exe-nxvm' && target !== 'src/nxvm_backend_interface.h' &&
        target !== 'src/nxvm_storage_interface.h' &&
        !target.startsWith('src/lib/') && !target.startsWith('src/kvm/') && !target.startsWith('src/emulator/'))
        throw Error('host imports guest code');
    if (to === 'lib/ini' || to === 'emulator/snapshot') {
        if (target === 'src/emulator/snapshot/snapshot_interface.h' && from === 'dll-nes/product') return;
        throw Error('unauthorized INI or snapshot');
    }
    if (from.startsWith('ibmpc-machine/') && from !== 'ibmpc-machine/backend' &&
        (to === 'ibmpc-machine/backend' || to === 'ibmpc-product')) throw Error('upward machine import');
    if (isApp(from) && isApp(to) &&
        from.split('/')[0] !== to.split('/')[0]) throw Error('foreign App');
    if (!isApp(from) && isApp(to)) throw Error('upward App import');
    // The guest driver consumes the Board wire protocol, never the device implementation.
    if (file === 'src/dll-runos/addon/wddm/contract.h' &&
        target === 'src/dll-runos/board/transfer_interface.h') return;
    if (!test && !isTest(file) && /^(dll-(nes|raidenii|runos))\//.test(from) &&
        to.split('/')[0] === from.split('/')[0] &&
        !dependencies[from]?.includes(to.split('/')[1])) throw Error('upward import');
    if (target === 'src/x86-core-base/machine/runtime_interface.h' &&
        !['src/x86-core-soft/machine/machine.h', 'src/x86-core-whp/machine.c'].includes(file))
        throw Error('runtime access outside backend');
    if (target === 'src/x86-core-base/machine/transaction_interface.h' &&
        file !== 'src/x86-core-whp/management.c') throw Error('transaction access outside backend');
}

function check(files, file, source) {
    if (/^src\/(?:dll-[^/]+|ibmpc-(?:machine|product))\//.test(file) &&
        /\b(?:emulator_product_run|emulator_product_definition|emulator_session_presentation_options|emulator_product_monitor_format_window_(?:status|titles)|emulator_product_monitor_provider_open|initial_full_screen|console_control|ini_path|lib_ini_next)\b|(?:->|\.)presentation\b|"(?:common|\[common\]|nxvm\.ini)"/.test(source))
        throw Error('Host presentation outside exe-nxvm: ' + file);
    if (file.startsWith('src/exe-nxvm/') && /(?:->|\.)handle_window_close\s*=[^=]/.test(source))
        throw Error('Window close belongs to products: ' + file);
    for (const [, raw] of includes(source)) {
        const match = /^(?:"([^"]+)"|<([^>]+)>)\s*$/.exec(raw);
        if (raw === 'VM_PRODUCT_BINDING_HEADER' &&
            file === 'test/dll-5170/integration/ini_cmos_seed_smoke.c') {
            for (const app of ['nxvm', '5160', '5170']) {
                const dir = 'src/dll-' + app;
                const binding = 'dll-' + app + '/product_binding_interface.h';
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
            if (match[2] && !name.startsWith('.') && !/^(src|test|dll-|exe-|lib|emulator|x86-)/.test(name)) continue;
            if (file === 'src/dll-runos/machine/gpu.c' && name === 'runos_shaders.h') continue;
            if (file === 'test/dll-runos/integration/firmware/check.c' && name === 'memory_rom.h') continue;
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
assert.throws(() => verify('src/nxvm_backend_interface.h',
    'src/ibmpc-machine/backend/ini_interface.h'), /non-scalar launch/);
assert.throws(() => verify('src/ibmpc-machine/backend/pc_interface.h',
    'src/ibmpc-hardware/chips/video/video_interface.h'), /PC launch outside/);
verify('src/dll-nxvm/main.c', 'src/ibmpc-machine/backend/pc_interface.h');
assert.throws(() => verify('src/dll-nes/product/main.c',
    'src/ibmpc-machine/backend/pc_interface.h'), /PC launch outside/);
assert.throws(() => verify('src/lib/base/process.c',
    'src/nxvm_backend_interface.h'), /launch ABI outside/);
assert.throws(() => verify('src/dll-runos/board/pci.c',
    'src/nxvm_backend_interface.h'), /launch ABI outside/);
verify('src/exe-nxvm/config_interface.h', 'src/nxvm_backend_interface.h');
verify('test/dll-runos/integration/product/main.c', 'src/exe-nxvm/config_interface.h');
assert.throws(() => verify('src/dll-runos/product/main.c',
    'src/exe-nxvm/config_interface.h'), /foreign App/);
for (const guest of ['dll-nxvm', 'x86-core-soft', 'ibmpc-product', 'ibmpc-hardware'])
    assert.throws(() => verify('src/exe-nxvm/main.c',
        'src/' + guest + '/probe_interface.h'), /host imports guest code/);
const wire = 'src/dll-runos/addon/wddm/contract.h';
verify(wire, 'src/dll-runos/board/transfer_interface.h');
assert.throws(() => verify(wire, 'src/dll-runos/board/display_interface.h'), /upward import/);
assert.throws(() => verify('src/dll-nes/product/composition.c', 'src/exe-nxvm/product_interface.h'), /foreign App/);
assert.throws(() => verify('test/dll-nes/integration/native_console_smoke.c', 'src/exe-nxvm/config_interface.h'), /foreign App/);
for (const code of ['request->ini_path', 'settings.console_control', '"common"', 'emulator_product_run(p)'])
    assert.throws(() => check(files, 'src/dll-nes/product/config.c', code), /Host presentation/);
assert.throws(() => check(files, 'src/exe-nxvm/product.c', 'command.handle_window_close = close;'),
    /Window close belongs to products/);
assert.throws(() => check(files, wire, '#include "runos_shaders.h"'), /unknown include/);
for (const app of ['dll-runos', 'dll-nes', 'dll-raidenii'])
    assert.throws(() => verify('src/' + app + '/product/config.c',
        'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
for (const layer of ['machine', 'board', 'firmware', 'storage'])
    assert.throws(() => verify('src/dll-runos/' + layer + '/bad.c',
        'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/ibmpc-machine/backend/ini.c',
    'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/ibmpc-machine/runtime/machine.c',
    'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/ibmpc-machine/backend/ini.c',
    'src/emulator/snapshot/snapshot_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/ibmpc-product/command.c',
    'src/lib/ini/ini_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/dll-runos/product/config.c',
    'src/emulator/snapshot/snapshot_interface.h'), /unauthorized INI or snapshot/);
assert.throws(() => verify('src/lib/ini/ini.c',
    'src/dll-nes/product/command_interface.h'), /upward App import/);
const probe = 'src/dll-nes/core/probe_interface.h';
const headers = new Set(['src/dll-nes/machine/driver_interface.h', 'test/setup/console_process_interface.h',
    'src/dll-nes/machine/driver.h', 'src/dll-nes/machine/driver.c', 'src/lib/types/scalar_interface.h']);
check(headers, probe, '#include "lib/types/scalar_interface.h"');
for (const [line, expected] of [
    ['#include "machine/driver.c"', /implementation/],
    ['#include "machine/driver_interface.h"', /upward/],
    ['#inc\\\nlude/**/"machine/driver.h"', /private/],
    ['#include <test/setup/console_process_interface.h>', /production/],
    ['#include HEADER', /computed/]
]) assert.throws(() => check(headers, probe, line), expected);
