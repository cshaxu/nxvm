'use strict';

// Real guest inputs remain local. Direct tests use private copies. SP2 uses Overlay.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const { stage, vm } = require('./stage.cjs');
const [kind, binary, native, prefix, host] = process.argv.slice(2);
const work = require('../../../../tools/shared/workspace.js').fixture(path.basename(prefix));
const { media, dos, dosHash } = require('../../storage/fixed.cjs');
const run = (cmd, ...args) => execFileSync(cmd, args, { cwd: work, stdio: 'inherit',
    timeout: 160000, windowsHide: true });

async function verifyDisk(file, expected) {
    const digest = createHash('sha256');
    for await (const chunk of fs.createReadStream(file, { highWaterMark: 1024 * 1024 })) digest.update(chunk);
    assert.equal(digest.digest('hex'), expected);
}

async function main() {
    if (kind === 'linear') {
        process.chdir(work);
        const { target } = require('./dos-com.cjs')(binary, host, kind);
        return run(native, target, kind);
    }
    if (['dos', 'graphics', 'qualify', 'pci'].includes(kind)) {
        const script = kind === 'dos' ? '../storage/dos.cjs' : kind + '.cjs';
        return run(process.execPath, path.resolve(__dirname, script), binary, native, host);
    }
    assert(['sp2', 'native'].includes(kind));
    const guest = stage(work, binary, host);
    const sp2 = kind === 'sp2';
    const source = sp2 ? path.join(media, 'win2k_installed.vhd') : dos;
    const expected = sp2 ? 'd056cf0e27f6f81f4406b0b9648c44df69ec66834a5751a1ae069d497c78876d' : dosHash;
    await verifyDisk(source, expected);
    const ini = path.join(work, 'nxvm.ini');
    const config = '[machine]\nscsi_controller=pcscsi\nboot_sequence=hdd,usb,cdrom,fdd\nfixed_disk0=' + source + '\nfixed_disk0_mode=overlay\n';
    fs.writeFileSync(ini, vm + 'initial_full_screen=0\n' + config);
    try {
        if (sp2) run(native, guest, 'sp2');
        else {
            run(native, guest);
            fs.writeFileSync(ini, vm + 'initial_full_screen=1\n' + config);
            run(native, guest, 'fullscreen');
        }
    } finally {
        await verifyDisk(source, expected);
    }
}

main().catch(error => { console.error(error); process.exitCode = 1; });
