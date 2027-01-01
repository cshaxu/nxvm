'use strict';

module.exports = {
    runos: {
        accepts: name => name.startsWith('runos.') || name === 'x86-core-whp.links/app-runos',
        linkProof: 'x86-core-whp.links/app-runos',
        media: ['assets/runos/media/dos.vhd', 'assets/runos/media/win2k_installed.vhd',
            'assets/runos/bios.bin', 'assets/runos/vgabios-isavga.bin'],
        guests: ['runos.guest-sp2', 'runos.guest-native', 'runos.guest-graphics',
            'runos.guest-qualify', 'runos.guest-dos'],
        resources: [[/^runos\.guest-(native|sp2)$/, 'window-lifecycle']],
        // Each pipe probe uses its own machine, overlay and desktop.
        privateSession: true,
        unitPriority: 6,
        priority: /guest-sp2/,
        timeout: 1200,
        short: /^runos\.(service|bar|memory|acpi|machine|rom|cleanup\.)/
    }
};
