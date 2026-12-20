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
const disk = path.resolve('../nxvm-assets/media-nxvm/hdd_50m_win31.img');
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
        const { target } = require('./dos-com.cjs')(guest, disk, kind);
        return run(native, target, kind);
    }
    if (['dos', 'graphics', 'qualify', 'pci'].includes(kind)) {
        const script = kind === 'dos' ? '../storage/dos.cjs' : kind + '.cjs';
        return run(process.execPath, path.resolve(__dirname, script), guest, disk, native);
    }
    assert(['sp2', 'native'].includes(kind));
    if (kind === 'sp2') {
        const source = path.resolve(process.env.RUNOS_SP2_VHD || 'assets/runos/installed.vhd');
        const installed = 'dc76fd2f82efe94eb0aa2e1ff95e2f3f6ed25cb645eaa5ec5e861315b74f4231';
        await verifyDisk(source, installed);
        fs.writeFileSync(path.join(work, 'runos.ini'),
            '[media]\nfixed_disk0=' + source + '\nfixed_disk0_mode=overlay\n');
        try {
            run(native, guest, 'sp2');
        } finally {
            await verifyDisk(source, installed);
        }
        return;
    }
    const copy = require('../../storage/fixed.cjs').fixture('disk.vhd');
    fs.copyFileSync('assets/runos/dos.vhd', copy);
    await verifyDisk(copy, '4d3560511f9a3b9bf53867d675364dcc620715f962e50f845f32a664d953767b');
    fs.writeFileSync(path.join(work, 'runos.ini'), '[media]\nfixed_disk0=' + copy + '\n');
    run(native, guest);
}

main().catch(error => { console.error(error); process.exitCode = 1; });
