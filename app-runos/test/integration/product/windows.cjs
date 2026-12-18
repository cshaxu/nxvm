'use strict';

// Real guest inputs remain local. Only private copies are attached.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const [kind, binary, native, prefix] = process.argv.slice(2);
const work = fs.mkdtempSync(prefix + '-');
const disk = path.resolve('../nxvm-assets/media-nxvm/hdd_50m_win31.img');
const guest = path.join(work, 'runos.exe');
const run = (cmd, ...args) => execFileSync(cmd, args, { cwd: work, stdio: 'inherit',
    timeout: 160000, windowsHide: true });

async function main() {
    fs.copyFileSync(binary, guest);
    for (const file of ['bios.bin', 'vgabios-isavga.bin'])
        fs.copyFileSync(path.join('assets/runos', file), path.join(work, file));
    if (kind === 'linear') {
        process.chdir(work);
        const target = require('./dos-com.cjs')(guest, disk, kind);
        return run(native, target, kind);
    }
    if (['dos', 'graphics', 'qualify', 'pci'].includes(kind)) {
        const script = kind === 'dos' ? '../storage/dos.cjs' : kind + '.cjs';
        return run(process.execPath, path.resolve(__dirname, script), guest, disk, native);
    }
    assert(['sp2', 'native'].includes(kind));
    const sp2 = kind === 'sp2';
    const source = sp2 ? process.env.RUNOS_SP2_VHD || 'assets/runos/installed.vhd' : 'assets/runos/dos.vhd';
    const copy = path.join(work, 'disk.vhd');
    fs.copyFileSync(source, copy, fs.constants.COPYFILE_EXCL);
    const digest = createHash('sha256');
    for await (const chunk of fs.createReadStream(copy)) digest.update(chunk);
    assert.equal(digest.digest('hex'), sp2 ?
        'cc0036107c38b1782f121d8ae6aa3490799ceb23905082cb12f4abe3a0a9ce9e' :
        '4d3560511f9a3b9bf53867d675364dcc620715f962e50f845f32a664d953767b');
    fs.writeFileSync(path.join(work, 'runos.ini'), '[media]\nfixed_disk0=disk.vhd\n' +
        (sp2 ? 'fixed_disk0_mode=overlay\n' : ''));
    run(native, guest, ...(sp2 ? ['sp2'] : []));
}

main().catch(error => { console.error(error); process.exitCode = 1; });
