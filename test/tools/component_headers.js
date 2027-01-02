// Node resolves the repository include graph and checks each owner pair.
'use strict';

const fs = require('node:fs');
const path = require('node:path').posix;
const { execFileSync } = require('node:child_process');
const assert = require('node:assert/strict');

const { products, ab } = require('../../cmake/Products.json');
const { component, backend } = require('../../tools/shared/layers.js');
const { packages } = require('../../tools/shared/owners.js');
const { audit, policies, verifyGraph } = require('./ownership.js');
const portable = new Set(ab);
const grouped = new Set();
const restricted = new Set(Object.values(policies).flatMap(policy => policy.restricted || []));
const headerOwners = new Map();

// Public packages own inward-edge checks. Here identify the endpoints of
// repository edges, including test-only and host-specific exceptions.
function owner(file) {
    const [root, layer, part, sub] = file.split('/');
    if (root === 'tools') return 'tools';
    if (portable.has(layer)) {
        if (!grouped.has(layer)) return layer;
        return layer + '/' + (part === 'audio' ? sub : part);
    }
    const groups = policies[layer]?.subgroups;
    if (groups) return layer + '/' + (groups.includes(part) ? sub : part);
    return /^app-/.test(layer) && /^(integration|support|diagnostic|firmware)$/.test(part)
        ? layer + '/' + part : layer;
}

function resolve(files, file, name, policy) {
    // Lib configures os_* aliases from the selected platform declarations.
    const native = /^lib\/types\/os_(\w+_interface\.h)$/.exec(name);
    if (native) {
        const platform = file.includes('/linux/') ? 'linux' : 'win32';
        const header = 'src/lib/types/' + platform + '/' + native[1];
        return files.has(header) ? header : undefined;
    }
    const roots = [path.dirname(file), '.', 'src', 'test'];
    roots.push('src/' + file.split('/')[1], 'src/x86-core-base/machine');
    if (policy?.includeRoots?.[file]) roots.push(policy.includeRoots[file]);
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

function launchEdge(file, from, target, policy) {
    if (target === 'src/exe-nxvm/nxvm_backend_interface.h') {
        if (policy?.launch?.includes(file) || /^src\/app-[^/]+\/(?:product\/|main[.]c$)/.test(file) ||
            file === 'test/integration/exe-nxvm/backend.c') return true;
        throw Error('launch ABI outside App composition');
    }
    if (target === 'src/exe-nxvm/nxvm_storage_interface.h' &&
        (file.startsWith('src/app-') || file === 'test/integration/exe-nxvm/backend.c')) return true;
    if (file === 'src/ibmpc-machine/backend/pc_interface.h' &&
        !target.startsWith('src/ibmpc-machine/backend/') && !target.startsWith('src/lib/types/'))
        throw Error('PC launch outside composition');
    if (target === 'src/ibmpc-machine/backend/pc_interface.h') {
        const app = products[backend(from)];
        if (!app?.uses.includes('ibmpc-machine') || file !== 'src/' + from + '/' + app.entry)
            throw Error('PC launch outside PC entry');
    }
    return false;
}

function verify(file, from, target, policy) {
    if (target.startsWith('tools/test-launcher/') && !file.startsWith('tools/test-launcher/')) {
        if (target !== 'tools/test-launcher/private_console_interface.h' || !isTest(file) ||
            (file.startsWith('test/integration/shared/') &&
            !/^test\/integration\/shared\/(lib_console_broker_display|kvm_console_broker_display|kvm_frontend)_smoke\.c$/.test(file)))
            throw Error('unauthorized test launcher import');
        return;
    }
    if (file.startsWith('test/integration/shared/') && isTest(target)) {
        const allowed = Object.entries(hostFixtures).some(([fixture, consumers]) =>
            target === 'test/' + fixture + '_interface.h' &&
            consumers.some(name => file === 'test/integration/shared/' + name + '_smoke.c'));
        if (!allowed) throw Error('foreign host fixture');
        return;
    }
    if (!headerOwners.has(target)) headerOwners.set(target, owner(target));
    const to = headerOwners.get(target);
    const test = isTest(target);
    if (test && !isTest(file)) throw Error('production uses test code');
    // Owner-local unit probes may compile the implementation with fault injection.
    if (from === to && file.startsWith('test/') && file.endsWith('.c') &&
        !file.includes('/integration/') && (target.startsWith('src/') || test)) return;
    if (!target.endsWith('.h')) throw Error('implementation import');
    if (file === 'src/exe-nxvm/nxvm_backend_interface.h' && target !== 'src/lib/types/scalar_interface.h')
        throw Error('non-scalar launch ABI dependency');
    if (from === to) return;
    if (!target.endsWith('_interface.h')) throw Error('private import');
    if (launchEdge(file, from, target, policy)) return;
    if (restricted.has(target) && !policy?.imports?.[file]?.includes(target))
        throw Error('restricted interface outside backend');
    const granted = policy?.grants?.[file]?.includes(target);
    if (granted && (target.startsWith('src/exe-nxvm/') || target === 'src/lib/ini/ini_interface.h')) return;
    if (file === 'src/exe-nxvm/config.c' && target === 'src/lib/ini/ini_interface.h') return;
    if (file === 'test/exe-nxvm/config.c' &&
        (target === 'test/lib/base/path_probe_interface.h' || target === 'test/lib/storage/document_interface.h')) return;
    if (from === 'exe-nxvm' &&
        !target.startsWith('src/lib/') && !target.startsWith('src/kvm/') && !target.startsWith('src/emulator/'))
        throw Error('host imports guest code');
    const [consumer, unit] = from.split('/');
    if (to === 'lib/ini' || to === 'emulator/snapshot') {
        if (target === 'src/emulator/snapshot/snapshot_interface.h' && unit && unit === policy?.snapshot) return;
        throw Error('unauthorized INI or snapshot');
    }
    if (from.startsWith('ibmpc-machine/') && from !== 'ibmpc-machine/backend' &&
        (to === 'ibmpc-machine/backend' || to === 'ibmpc-product')) throw Error('upward machine import');
    const [provider, dependency] = to.split('/');
    if (isApp(to) && consumer !== provider) throw Error('foreign App');
    if (!granted && !test && !isTest(file) && policy?.edges && provider === consumer &&
        !policy.edges[unit]?.includes(dependency)) throw Error('upward import');
}

function verifyBindings(files) {
    for (const [id, app] of Object.entries(products)) {
        if (!app.binding) continue;
        const name = component(id);
        const binding = name + '/product_binding_interface.h';
        const build = fs.readFileSync('src/' + name + '/CMakeLists.txt', 'utf8');
        assert(build.includes('set(NXVM_PRODUCT_BINDING_HEADER ' + binding + ')'));
        assert(files.has('src/' + binding));
    }
}

function check(files, file, source) {
    if (file.startsWith('test/') && /\bCreateProcess[AW]?\s*\(/.test(source) &&
        file !== 'test/app-runos/addon/wddm/shared_process.h' &&
        !(file === 'test/app-nes/diagnostic/performance_process.c' && /\bCREATE_NO_WINDOW\b/.test(source)))
        throw Error('Use the shared private process launcher');
    if (file.startsWith("test/") &&
        /\b(?:AllocConsole|lib_win32_alloc_console|CREATE_NEW_CONSOLE|CreateDesktop[AW]|SwitchDesktop)\b/.test(source))
        throw Error("Use the shared private desktop and console launcher");
    if (/^src\/(?:app-[^/]+|ibmpc-(?:machine|product))\//.test(file) &&
        /\b(?:emulator_product_run|emulator_product_definition|emulator_session_presentation_options|emulator_product_monitor_format_window_(?:status|titles)|emulator_product_monitor_provider_open|initial_full_screen|console_control|ini_path|lib_ini_next)\b|(?:->|\.)presentation\b|"(?:common|\[common\]|nxvm\.ini)"/.test(source))
        throw Error('Host presentation outside exe-nxvm: ' + file);
    if (file.startsWith('src/exe-nxvm/') && /(?:->|\.)handle_window_close\s*=[^=]/.test(source))
        throw Error('Window close belongs to products: ' + file);
    const from = owner(file);
    const policy = policies[file.split('/')[1]];
    for (const [, raw] of includes(source)) {
        const match = /^(?:"([^"]+)"|<([^>]+)>)\s*$/.exec(raw);
        if (raw === 'VM_PRODUCT_BINDING_HEADER' && file === policy?.bindingProbe) {
            verifyBindings(files);
            continue;
        }
        if (!match) throw Error('computed include ' + raw);
        const name = match[1] || match[2];
        if (name.includes('\\')) throw Error('backslash include ' + name);
        const target = resolve(files, file, name, policy);
        if (!target) {
            if (match[2] && !name.startsWith('.') && !/^(src|test|app-|exe-|lib|emulator|x86-)/.test(name) &&
                !packages.includes(name.split('/')[0])) continue;
            if (policy?.generated?.[file] === name) continue;
            throw Error('unknown include ' + name);
        }
        try {
            verify(file, from, target, policy);
        } catch (error) {
            throw Error(target + ' ' + error.message);
        }
    }
}

const ownership = audit();
const files = new Set(execFileSync('git', ['ls-files', '--cached', '--others', '--exclude-standard', '-z'],
    { windowsHide: true, encoding: 'utf8', maxBuffer: 16000000 }).split('\0').filter(file => /\.(c|h|c\.in)$/.test(file) && fs.existsSync(file)));
for (const target of restricted) assert(files.has(target), 'Missing restricted interface: ' + target);
for (const file of files) {
    const match = /^src\/([^/]+)\/[^/]+\//.exec(file);
    if (match && portable.has(match[1])) grouped.add(match[1]);
}
for (const file of files) {
    if (file.startsWith('test/') && file.includes('/integration/') && packages.includes(file.split('/')[1]))
        throw Error('Integration source in public package: ' + file);
    try {
        const source = fs.readFileSync(file, 'utf8');
        ownership.check(file, source);
        check(files, file, source);
    } catch (error) {
        console.error(file, error.message);
        process.exitCode = 1;
    }
}

ownership.finish();
if (process.argv[2]) verifyGraph(process.argv[2]);
