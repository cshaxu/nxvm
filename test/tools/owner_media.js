'use strict';

// Coordinate real owner inputs and disposable product layouts, never an
// installed executable. CTest owns the deadline and the desktop lease.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { execFileSync, spawnSync } = require('node:child_process');
const { hash } = require('../../tools/shared/publication.js');
const [app, mode, prefix, binary, probe, helper, host, consoleProbe] = process.argv.slice(2);
const work = require('../../tools/shared/workspace.js').fixture(path.basename(prefix));
const media = path.resolve('../nxvm-assets');
const owner = app.replace(/-whp$/, '');
const fixture = 'test/' + require('../../tools/shared/layers.js').component(owner) + '/integration/nxvm.ini';
const base = 'assets/' + owner + '/' + owner;
const run = (program, ...args) => execFileSync(program, args, {
    cwd: work, windowsHide: true, encoding: 'utf8', timeout: 300000
});

function nesProduct(file) {
    const exe = path.join(work, path.basename(host));
    const dll = path.join(work, path.basename(binary));
    const config = path.join(work, 'nxvm.ini');
    fs.copyFileSync(host, exe);
    fs.copyFileSync(binary, dll);
    const vm = '[common]\nbackend=' + path.basename(binary) + '\ndisplay=window\nconsole_control=1\n';
    for (const [body, code] of [['[nes]\nunknown=x.nes', 2],
        ['[nes]\nrom=missing.nes', 1]]) {
        fs.writeFileSync(config, vm + body);
        const result = spawnSync(exe, [], { cwd: work, windowsHide: true, timeout: 15000, encoding: 'utf8' });
        assert.equal(result.status, code, result.stderr);
        if (code === 2) assert.match(result.stderr, /NES: invalid arguments/);
    }
    // A cartridge can create a .sav file. Keep every write in the private root.
    const cart = path.join(work, 'fixture game.nes');
    fs.copyFileSync(file, cart);
    const ini = vm + '[runos]\nfixed_disk0=ignored\n[nes]\nrom="fixture game.nes"\n';
    fs.writeFileSync(config, ini);
    run(consoleProbe, exe, work);
    assert.equal(hash(cart), hash(file));
    assert.equal(hash(exe), hash(host));
    assert.equal(hash(dll), hash(binary));
    assert.equal(fs.readFileSync(config, 'utf8'), ini);
}

function nes() {
    const [rom, mapper] = { NROM: ['smb1', 0], MMC1: ['drmario', 1], UXROM: ['jackal', 2],
        MMC3: ['smb2', 4], MMC3_SMB3: ['smb3', 4], MMC3_TMNT3: ['tmnt3', 4] }[mode];
    const file = path.join(media, 'roms-mynes', rom + '.nes');
    const before = hash(file);
    for (const key of Object.keys(process.env))
        if (/^MYNES_OWNER_/i.test(key)) delete process.env[key];
    process.env['MYNES_OWNER_' + mode + '_ROM'] = file;
    process.env.MYNES_OWNER_TEXT_FRAMES = '1';
    const output = run(probe);
    console.log(output);
    for (const frame of ['graphics', 'text'])
        assert(output.includes('mapper=' + mapper + ' frame=' + frame + ' slices=20000 '));
    assert.equal(output.match(/trap=0/g)?.length, 2);
    if (mode === 'NROM') {
        console.log(run(helper, file));
        nesProduct(file);
    }
    assert.equal(hash(file), before);
}

function desktop() {
    const pc = app === 'mypc110';
    let seed = base + (pc ? '-dstn.cmos' : '.cmos');
    for (const stage of pc ? ['fresh', 'cycle'] : ['cycle']) {
        const dir = path.join(work, stage);
        const card = pc ? 'pc110/pc110-personaware-slave.img' : 'ob300/system10-aba-common.bin';
        const disk = pc ? 'pc110/pc110-personaware-master-derived.img' : 'ob300/ob300-c.img';
        const crc = pc ? '68a22286' : '302f07c5';
        execFileSync(process.execPath, ['test/dll-ob300/integration/desktop_probe.js',
            '--exe', host, '--dll', binary, '--ini', fixture, '--card', path.join(media, 'media-nxvm', card),
            '--disk', path.join(media, 'media-nxvm', disk), '--cmos', seed, '--native-probe', probe,
            '--complete-crc', crc, '--work', dir, '--seconds', '235', '--standard',
            ...(pc ? ['--pc110'] : []), stage === 'fresh' ? '--fresh' : '--lifecycle'],
        { stdio: 'inherit', windowsHide: true, timeout: 810000 });
        const result = JSON.parse(fs.readFileSync(path.join(dir, 'result.json')));
        console.log('Desktop evidence', stage, JSON.stringify(result));
        assert(result.inputs_unchanged && result.pause_resume_exit && result.speed === 'standard');
        assert.equal(result.input_sha256.exe, hash(host));
        assert.equal(result.input_sha256.dll, hash(binary));
        assert.equal(result.samples.at(-1).crc, crc);
        if (stage === 'cycle') assert.equal(result.desktop_frames.length, 3);
        if (pc) {
            assert(result.isolated && result.enterFrames.length === (stage === 'fresh' ? 2 : 0));
            assert(result.samples.some(x => ['67ceedb2', 'f6f9c88f'].includes(x.crc)));
            seed = path.join(dir, 'product/assets/mypc110/mypc110-host-dstn.cmos');
        }
    }
}

function guest() {
    const target = path.join(work, path.basename(host));
    const modulePath = path.join(work, path.basename(binary));
    fs.copyFileSync(binary, modulePath);
    fs.copyFileSync(host, target);
    const ini = fs.readFileSync(fixture, 'utf8')
        .replace(/^backend=.+$/m, 'backend=' + path.basename(binary))
        .replaceAll('../../../../nxvm-assets', media.replaceAll('\\', '/'))
        .replace('console_control=0', mode === 'dos' ? 'console_control=0' : 'console_control=1');
    const config = path.join(work, 'nxvm.ini');
    fs.writeFileSync(config, ini);
    if (app === 'myraidenii') {
        const roms = ini.split(/\r?\n/).filter(line => line.includes('media-myraidenii/'))
            .map(line => line.split('=')[1]);
        assert.equal(roms.length, 12);
        const before = roms.map(hash);
        console.log(run(probe, ...roms), run(helper, target, work));
        assert.deepEqual(roms.map(hash), before);
    } else {
        const log = path.join(work, 'console.log');
        run(helper, probe, target, work, mode, log, path.join(work, 'window.bmp'));
        const output = fs.readFileSync(log, 'utf8');
        assert(output.includes('exit=0') && output.includes('PAUSE_ACK=1'));
    }
    assert.equal(hash(target), hash(host));
    assert.equal(hash(modulePath), hash(binary));
    assert.equal(fs.readFileSync(config, 'utf8'), ini);
}

if (app === 'mynes') nes();
else if (mode === 'desktop') desktop();
else guest();
