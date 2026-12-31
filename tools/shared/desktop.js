'use strict';

// Bootstrap once per driver and forward the original argv without a shell.
const path = require('node:path');
const { execFileSync, spawnSync } = require('node:child_process');
let launcher;
function desktop() {
    if (!launcher) {
        const image = execFileSync(require('./cmake.js').cmake, ['-P', path.join(__dirname, 'desktop.cmake')],
            { encoding: 'utf8', windowsHide: true, timeout: 60000 }).trim();
        if (!path.isAbsolute(image)) throw Error('Expected private desktop launcher');
        launcher = image;
    }
    return launcher;
}

module.exports = { desktop };
if (require.main === module) {
    const child = spawnSync(desktop(), process.argv.slice(2), { stdio: 'inherit', windowsHide: true });
    if (child.error) throw child.error;
    process.exitCode = child.status ?? 1;
}
