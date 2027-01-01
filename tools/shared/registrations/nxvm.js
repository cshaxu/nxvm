'use strict';

// Traditional board profiles share media and configuration even in L2.
const board = { profileTests: true, lease: ':profile', priority: /\/setup|boot-matrix/, unitPriority: 6 };
const portable = { unitPriority: 9, privateDesktop: true };
module.exports = {
    my5160: board,
    my5170: board,
    myob300: {
        ...portable,
        owns: ['repository.myob300-desktop-data'],
        scripts: ['repository.myob300-desktop-data'],
        native: ['myob300.integration/desktop']
    },
    mypc110: {
        ...portable,
        native: ['desktop', 'service-admission', 'service-resume', 'dstn-cmos-host',
            'artifact-firmware-host'].map(id => 'mypc110.integration/' + id),
        lanes: { firmware: /^mypc110\.integration\/real-firmware-(fdc-reset|resume-boot-handoff|cold-boot-handoff)$/ },
        resources: [
            [/\/real-firmware-/, 'pc110-firmware'],
            [/dstn-cmos|\/service-resume$/, 'pc110-cmos']
        ],
        long: /\/real-firmware-/,
        short: /^mypc110\.integration\/(dstn-firmware|service-admission|product-composition|artifact-)/
    },
    nxvm: {
        defaultTests: true,
        priority: /boot-matrix/,
        required: ['nxvm.integration/window'],
        native: [
            'integration.app-default-test-integration-dos-nxvm-control-lifecycle-whp',
            'integration.app-default-test-integration-hdd-nxvm-int13-pio-whp',
            'integration.app-default-test-diagnostic-linear-hardware',
            'nxvm-whp.integration/window', 'nxvm-whp.integration/dos'
        ],
        lanes: { media: /^integration\.(app-default-test-integration-|vm-profile-floppy-boot-matrix\.)/ },
        resources: [
            [/app-default-test-nxvm-runner-display-cadence/, 'desktop'],
            [/app-default-test-diagnostic-linear-/, 'linear-display'],
            [/session-ini-status|ibmpc-machine-test-backend-integration-product-ini-identity/, ':ini']
        ],
        short: /^integration\.app-default-test-integration-dos-nxvm-(timer-firmware|dos-|fdc-read-track)/,
        grouped: /^integration\.app-default-test-integration-(dos|hdd)-nxvm-(debug-pause|unified-debug|cga-|no-media-video|ega-|mouse-driver|hdc-hdd|default-profile|full-pc|int13-|ata-pio)/
    }
};
