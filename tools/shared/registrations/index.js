'use strict';

// CTest supplies actual commands, properties and locks. These declarations
// describe cross-graph obligations that individual CTest trees cannot see.
const { products, ab: portable, cd } = require('../../../cmake/Products.json');
const ab = [...portable];
ab.splice(3, 0, 'host');
const packages = [...portable, ...cd];
const profiles = {};
const required = {
    host: ['exe-nxvm.config', 'exe-nxvm.presentation', 'exe-nxvm.services',
        'exe-nxvm.manifest', 'exe-nxvm.test-manifest'],
    repository: ['repository.coverage', 'repository.handoff', 'repository.publication', 'repository.impact']
};
const policies = {
    repository: { unitPriority: 7, blockers: ['repository.coverage', 'repository.headless-run-behavior'],
        // The isolation regression deliberately launches two children.
        slots: { 'repository.coverage': 2 } },
    platform: { resources: [[/\/kvm_window_modal$/, 'window-lifecycle']], grouped: /^x86-core-whp\.integration\// },
    lib: { balanced: true, resources: [[/console/, 'desktop'], [/audio|midi/, 'native_midi']] },
    kvm: { balanced: true },
    'ibmpc-hardware': { spread: true },
    'x86-core-soft': { spread: true }
};
const nativeTests = new Map([['ibmpc-machine.integration/backend_contract_whp', 'x86-core-whp']]);
const assigned = new Map();
const scripts = new Set();
const scratch = new Map([['repository.headless-run-behavior', '']]);
const boardProfiles = [];
let defaultApp;
for (const [app, { owner, profile }] of Object.entries(products)) {
    const policy = require('./' + owner + '.js')[app] || {};
    policies[app] = policy;
    if (profile !== 'default') profiles[profile] = app;
    if (policy.profileTests) boardProfiles.push(app);
    if (policy.required) required[app] = policy.required;
    for (const name of policy.scripts || []) scripts.add(name);
    for (const [name, work] of policy.scratch || []) scratch.set(name, work);
    if (policy.defaultTests) defaultApp = app;
    for (const name of policy.owns || []) assigned.set(name, app);
    for (const name of policy.native || []) nativeTests.set(name, app);
}

const integration = {
    host: ['loader'],
    lib: ['native_midi_output', 'console_broker_display'],
    kvm: ['console_broker_display', 'kvm_frontend', 'kvm_window_modal', 'kvm_window_retirement']
};
const native = {
    'ibmpc-machine': ['backend_contract_whp'],
    'x86-core-whp': ['layers', 'executor', 'machine', 'management', 'deadline', 'mapping', 'poll', 'cleanup']
};

// A declaration does not count as a pass. Require actual CTest entries
// in both graphs, and in each dedicated product profile.
function verifyRegistrations(plans) {
    for (const app of boardProfiles) {
        const key = 'x64-' + products[app].profile;
        if (!plans.has(key)) throw Error('Missing profile: ' + key);
    }
    for (const width of ['x64', 'x86']) {
        const prefix = width + '-default.';
        for (const [owner, probes] of Object.entries(width === 'x64' ? { ...integration, ...native } : integration)) {
            const key = prefix + (owner === 'host' ? owner : 'platform');
            for (const probe of probes)
                if (plans.get(key)?.get(owner + '.integration/' + probe) !== 'integration')
                    throw Error('Missing integration: ' + key + '/' + probe);
        }
        for (const [owner, names] of Object.entries(required))
            for (const name of names)
                if (!plans.get(prefix + owner)?.has(name))
                    throw Error('Missing registration: ' + prefix + owner + '/' + name);
    }
}

module.exports = { scripts, scratch, ab, cd, packages, products, profiles, policies, assigned, nativeTests,
    boardProfiles, defaultApp, verifyRegistrations };
