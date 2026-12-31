'use strict'

const fs = require('node:fs')
const path = require('node:path')

const vm = '[common]\nbackend=runoswhp.dll\n'

// A private host/DLL pair or a directly linked test-only firmware probe.
function stage(dir, binary, host, monitor = false) {
    const exe = path.join(dir, host ? 'nxvm64.exe' : path.basename(binary))
    fs.copyFileSync(host || binary, exe)
    if (host) fs.copyFileSync(binary, path.join(dir, 'runoswhp.dll'))
    if (!monitor) {
        const resources = path.join(dir, 'runos')
        fs.mkdirSync(resources)
        for (const file of ['bios.bin', 'vgabios-isavga.bin'])
            fs.copyFileSync(path.join(path.dirname(binary), 'runos', file), path.join(resources, file))
    }
    return exe
}

module.exports = { stage, vm }
