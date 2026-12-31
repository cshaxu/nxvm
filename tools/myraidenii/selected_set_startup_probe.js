'use strict';

// Exact argument arrays and visible product observation require Node process
// handles. The verified headless runner owns bounded diagnostic child trees.
const fs = require('node:fs');
const path = require('node:path');
const { spawn, spawnSync } = require('node:child_process');
const { once } = require('node:events');
const { verifyInventory } = require('./verify_rom_inventory');
const root = path.resolve(__dirname, '../..');
const roles = ['program-even', 'program-odd', 'sound-program', 'characters',
    'background-1', 'background-2', 'sprites-1', 'sprites-2', 'sprites-3',
    'sprites-4', 'samples-1', 'samples-2'];
const controls = ['coin-start-held', 'coin-start-pulse', 'coin-start-sequence', 'coin-start-frame-sequence'];

function options(args) {
    const values = new Map();
    const keys = ['inventory', 'archive', 'probe', 'product', 'backend', 'product-smoke',
        'temporary-root', 'instruction-budget', 'observe-seconds'];
    for (let i = 0; i < args.length; i++) {
        const key = args[i].startsWith('--') ? args[i].slice(2) : '';
        if (values.has(key) || (!keys.includes(key) && !controls.includes(key))) {
            throw new Error(`Invalid or duplicate option: ${args[i]}`);
        }
        if (controls.includes(key)) values.set(key, true);
        else {
            const value = args[++i];
            if (!value || value.startsWith('--')) throw new Error(`Missing value for --${key}`);
            values.set(key, value);
        }
    }
    for (const key of ['inventory', 'archive', 'temporary-root']) {
        if (!values.has(key)) throw new Error(`Missing --${key}`);
    }
    const probe = values.has('probe');
    const product = values.has('product');
    const smoke = values.has('product-smoke');
    const selected = controls.filter(key => values.has(key));
    if (probe === product || product !== values.has('backend') || (smoke && !product) || selected.length > 1 ||
        (!probe && (selected.length || values.has('instruction-budget'))) ||
        ((!product || smoke) && values.has('observe-seconds'))) throw new Error('Incompatible diagnostic options');
    function integer(key, low, high, fallback) {
        const value = values.get(key);
        if (value === undefined) return fallback;
        if (!/^\d+$/.test(value) || Number(value) < low || Number(value) > high) {
            throw new Error(`--${key} must be between ${low} and ${high}`);
        }
        return Number(value);
    }
    return { values, mode: probe ? 'probe' : smoke ? 'smoke' : 'product', selected,
        budget: integer('instruction-budget', 2000000, 100000000, 2000000),
        seconds: integer('observe-seconds', 1, 60, 10) };
}

function supervisor() {
    const check = spawnSync(require('../shared/cmake.js').cmake, ['-DHEADLESS_RUN_PRINT_PATH=ON', '-P',
        path.join(root, 'tools/shared/headless_run.cmake')], { encoding: 'utf8', windowsHide: true });
    if (check.error) throw check.error;
    if (check.status !== 0) throw new Error(check.stderr.trim());
    return check.stdout.trim();
}

function runBounded(supervisorPath, target, args, cwd) {
    const result = spawnSync(supervisorPath, ['--tray=false', '--timeout', '180s', '--', require('../shared/desktop.js').desktop(), target, ...args],
        { cwd, windowsHide: true, stdio: 'inherit' });
    if (result.error) throw result.error;
    if (result.status !== 0) throw new Error(`Diagnostic failed: ${result.status ?? result.signal}`);
}

async function observe(target, cwd, seconds) {
    const child = spawn(supervisor(), ['--tray=false', '--timeout', '180s', '--',
        require('../shared/desktop.js').desktop(), target], { cwd, stdio: 'ignore', windowsHide: true });
    const closed = once(child, 'close');
    let timer;
    try {
        const early = await Promise.race([closed, new Promise(resolve => { timer = setTimeout(resolve, seconds * 1000); })]);
        if (early) throw new Error(`Product exited before observation: ${early[0] ?? early[1]}`);
        console.log(`MYRAIDENII:PRODUCT-LAUNCH:OK pid=${child.pid} seconds=${seconds}`);
    } finally {
        clearTimeout(timer);
        if (child.pid && child.exitCode === null && child.signalCode === null) child.kill();
        await closed;
    }
}

async function main() {
    const { values, mode, selected, budget, seconds } = options(process.argv.slice(2));
    const binary = (key, extension = '.exe') => {
        const file = path.resolve(values.get(key));
        if (path.extname(file).toLowerCase() !== extension || !fs.statSync(file).isFile()) {
            throw new Error(`--${key} must identify a Windows ${extension} file`);
        }
        return file;
    };
    const target = binary(mode === 'probe' ? 'probe' : 'product');
    const backend = mode === 'probe' ? null : binary('backend', '.dll');
    const smoke = mode === 'smoke' ? binary('product-smoke') : null;
    const watchdog = mode === 'product' ? null : supervisor();
    const { inventory, contents } = verifyInventory(values.get('inventory'), values.get('archive'));
    const selectedImages = roles.map(role => {
        const entries = inventory.runtime_images.filter(image => image.role === role);
        if (entries.length !== 1) throw new Error(`Inventory does not define exactly one ${role} image`);
        return entries[0];
    });
    const temporary = path.resolve(values.get('temporary-root'));
    fs.mkdirSync(temporary, { recursive: true });
    const stage = require('../shared/workspace.js').fixture('selected-set-startup');
    function write(name, data) {
        const file = path.join(stage, name);
        const fd = fs.openSync(file, 'wx');
        try { fs.writeFileSync(fd, data); } finally { fs.closeSync(fd); }
        return file;
    }
    try {
        const images = selectedImages.map(image => write(image.name, contents.get(image.name)));
        if (mode === 'probe') {
            runBounded(watchdog, target, [...images, ...selected.map(key => '--' + key),
                `--instruction-budget=${budget}`], stage);
            return;
        }
        const name = path.basename(backend);
        fs.copyFileSync(backend, path.join(stage, name), fs.constants.COPYFILE_EXCL);
        const ini = ['[common]', 'backend=' + name, 'console_control=0', '[raidenii]',
            ...roles.map((role, index) => `${role.replaceAll('-', '_')}=${selectedImages[index].name}`)];
        write('nxvm.ini', ini.join('\r\n') + '\r\n');
        const product = path.join(stage, path.basename(target));
        fs.copyFileSync(target, product, fs.constants.COPYFILE_EXCL);
        if (mode === 'smoke') runBounded(watchdog, smoke, [product, stage], stage);
        else await observe(product, stage, seconds);
    } finally {
        if (fs.lstatSync(stage).isSymbolicLink()) throw new Error('Refusing linked temporary path');
        // Native children can create diagnostic files in this owned stage.
        fs.rmSync(stage, { recursive: true, force: false });
    }
}

main().catch(error => {
    console.error(error.message);
    process.exitCode = 1;
});
