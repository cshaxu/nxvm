'use strict';

// Real guest inputs remain local. Direct tests use private copies. SP2 uses Overlay.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const [kind, binary, native, prefix] = process.argv.slice(2);
const output = process.env.NXVM_TEST_OUTPUT || path.dirname(prefix);
const work = fs.mkdtempSync(path.join(output, path.basename(prefix)) + '-');
const { media, dos, dosHash } = require('../../storage/fixed.cjs');
const guest = path.join(work, 'runos.exe');
const run = (cmd, ...args) => execFileSync(cmd, args, { cwd: work, stdio: 'inherit',
    timeout: 160000, windowsHide: true });

async function verifyDisk(file, expected) {
    const digest = createHash('sha256');
    for await (const chunk of fs.createReadStream(file, { highWaterMark: 1024 * 1024 })) digest.update(chunk);
    assert.equal(digest.digest('hex'), expected);
}

async function main() {
    fs.copyFileSync(binary, guest);
    for (const file of ['bios.bin', 'vgabios-isavga.bin'])
        fs.copyFileSync(path.join('assets/runos', file), path.join(work, file));
    if (kind === 'linear') {
        process.chdir(work);
        const { target } = require('./dos-com.cjs')(guest, kind);
        return run(native, target, kind);
    }
    if (['dos', 'graphics', 'qualify', 'pci'].includes(kind)) {
        const script = kind === 'dos' ? '../storage/dos.cjs' : kind + '.cjs';
        return run(process.execPath, path.resolve(__dirname, script), guest, native);
    }
    assert(['sp2', 'native'].includes(kind));
    const sp2 = kind === 'sp2';
    const source = sp2 ? path.join(media, 'win2k_installed.vhd') : dos;
    const expected = sp2 ? 'cc294b08664ed773683ecbddb112e221ef274922ad4b797ef6ff0dec2b2b605a' : dosHash;
    await verifyDisk(source, expected);
    fs.writeFileSync(path.join(work, 'runos.ini'),
        '[media]\nfixed_disk0=' + source + '\nfixed_disk0_mode=overlay\n');
    try {
        if (sp2) run(native, guest, 'sp2');
        else run(native, guest);
    } finally {
        await verifyDisk(source, expected);
    }
}

main().catch(error => { console.error(error); process.exitCode = 1; });
