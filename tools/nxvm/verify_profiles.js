'use strict';

// Independent Ninja writers may overlap. Guest input, consoles and desktop
// probes run one profile at a time after all build workers have exited.
const path = require('node:path');
const { isMainThread, workerData } = require('node:worker_threads');
const { cmake } = require('../shared/cmake.js');
const { execute, suite, buildWorker, buildGroup } = require('./verify_windows.js');

const profiles = [
    ['model', 'compaq-deskpro-386-model-40-1200k', 'vm-model40-console-ini-smoke',
        'vm-model40-frame-start-smoke', 'vm-ini-cmos-seed-smoke'],
    ['at', 'ibm-5170-model-339-1200k', 'my5170-console-lifecycle-smoke', 'vm-ini-cmos-seed-smoke'],
    ['xt', 'ibm-5160-model-268-360k']
];
const probes = ['vm-model40-byob-retirement-capture', 'vm-model40-byob-dos-boot-probe'];
const tree = name => 'build/.ninja/gcc-x64-release-' + name;

function prepare(dir, supervisor, [name, profile, ...extras], jobs) {
    const run = (step, ...args) => execute(dir, name + step,
        [supervisor, '--tray=false', '--timeout', '7200s', '--', cmake, ...args]);
    run('-configure', '-S', '.', '-B', tree(name), '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
        '-DCMAKE_C_COMPILER=gcc', '-DPROJECT_ARTIFACT_ARCHITECTURE=x64',
        '-DREPOSITORY_USE_CCACHE=ON', '-DREPOSITORY_BUILD_NXVM=ON', '-DREPOSITORY_BUILD_WHP=OFF',
        '-DNXVM_PRODUCT_PROFILE=' + profile);
    run('-build', '--build', tree(name), '--parallel', String(jobs), '--target',
        'vm-profile-floppy-boot-matrix', 'pc-product-ini-identity-smoke', 'session-ini-status-smoke',
        ...extras, ...(name === 'model' ? probes : []));
}

async function verifyProfiles(dir, supervisor, serial) {
    await buildGroup(dir, supervisor, serial, profiles, args => buildWorker(args, __filename));
    for (const probe of probes)
        execute(dir, probe, [supervisor, '--tray=false', '--timeout', '300s', '--',
            path.resolve(tree('model'), probe + '.exe'), '--self-test']);
    for (const [name] of profiles)
        suite(dir, supervisor, tree(name), name, ['-L', '^integration$', '-R', '^integration[.]'],
            1, name === 'model' ? 330 : 300);
}

module.exports = verifyProfiles;
if (!isMainThread && require.main === module) prepare(...workerData);
