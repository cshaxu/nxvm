'use strict';

const rom = /^mynes\.integration\//;
const work = /^mynes\.integration\./;
module.exports = {
    mynes: {
        media: 'roms-mynes',
        scripts: ['mynes.core.snapshot-fields'],
        required: ['mynes.integration/NROM'],
        lanes: { rom },
        resources: [[work, ':nes-work'], [/native-(window|console)-smoke/, 'desktop']],
        grouped: work,
        priority: rom,
        deadline: [rom, 600]
    }
};
