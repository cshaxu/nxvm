'use strict';

// JS owns the observation plan, staged inputs, image encoding and JSON evidence.
// desktop_native.c owns only Win32 observations of its privately launched child.
const fs = require('node:fs');
const path = require('node:path');
const {createHash} = require('node:crypto');
const {spawn, spawnSync} = require('node:child_process');
const {deflateSync, crc32} = require('node:zlib');
const root = path.resolve(__dirname, '../../../..');
const check = (condition, message) => { if (!condition) throw new Error(message); };
function sha(file) {
    const hash = createHash('sha256');
    const buffer = Buffer.allocUnsafe(Math.min(fs.statSync(file).size || 1, 1024 * 1024));
    const fd = fs.openSync(file, 'r');
    try {
        let count;
        while ((count = fs.readSync(fd, buffer))) hash.update(buffer.subarray(0, count));
        return hash.digest('hex');
    } finally {
        fs.closeSync(fd);
    }
}
const sleep = milliseconds => new Promise(resolve => setTimeout(resolve, milliseconds));

function png(width, height, pixels) {
    const chunk = (kind, data) => {
        const output = Buffer.alloc(data.length + 12);
        output.writeUInt32BE(data.length);
        output.write(kind, 4, 'ascii');
        data.copy(output, 8);
        output.writeUInt32BE(crc32(output.subarray(4, -4)), output.length - 4);
        return output;
    };
    const header = Buffer.alloc(13);
    header.writeUInt32BE(width); header.writeUInt32BE(height, 4);
    header[8] = 8; header[9] = 6;
    const rows = Buffer.alloc((width * 4 + 1) * height);
    for (let y = 0; y < height; y++) for (let x = 0; x < width; x++) {
        const input = (y * width + x) * 4, output = y * (width * 4 + 1) + 1 + x * 4;
        rows[output] = pixels[input + 2]; rows[output + 1] = pixels[input + 1];
        rows[output + 2] = pixels[input]; rows[output + 3] = 255;
    }
    return Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),
        chunk('IHDR', header), chunk('IDAT', deflateSync(rows)), chunk('IEND', Buffer.alloc(0))]);
}

function stagedIni(text) {
    const sections = new Map();
    let section, key, indentation = 0;
    for (const line of text.split(/\r?\n/)) {
        const stripped = line.trim();
        if (/^[#;]/.test(stripped)) continue;
        if (!stripped) {
            if (section && key != null) section.set(key, section.get(key) + '\n');
            continue;
        }
        const indent = line.search(/\S/);
        if (section && key != null && indent > indentation) {
            section.set(key, section.get(key) + '\n' + stripped);
            continue;
        }
        const header = stripped.match(/^\[([^\]]+)\]/);
        if (header) {
            check(!sections.has(header[1]), `Duplicate INI section: ${header[1]}`);
            section = new Map(); sections.set(header[1], section); key = null;
            continue;
        }
        const option = stripped.match(/^([^=:]+?)\s*[:=]\s*(.*)$/);
        check(section && option, 'Invalid INI option or missing section');
        key = option[1].trim().toLowerCase(); indentation = indent;
        check(!section.has(key), `Duplicate INI option: ${key}`);
        section.set(key, option[2]);
    }
    check(sections.has('common') && sections.has('ob300'), 'INI requires common and ob300 sections');
    sections.get('common').set('console_control', '1');
    sections.get('ob300').set('fixed_disk0', '../../nxvm-assets/media-nxvm/ob300/ob300-c.img');
    sections.get('ob300').set('fixed_disk0_mode', 'overlay');
    const ordered = [...sections].filter(([name]) => name !== 'DEFAULT');
    if (sections.get('DEFAULT')?.size) ordered.unshift(['DEFAULT', sections.get('DEFAULT')]);
    return ordered.map(([name, fields]) => `[${name}]\n` + [...fields]
        .map(([key, value]) => `${key} = ${value.trimEnd().replace(/\n/g, '\n\t')}\n`).join('') + '\n').join('');
}

function options(argv) {
    const flags = new Set(['sample-rip', 'launch-selected', 'standard', 'power-key', 'lifecycle', 'pc110', 'fresh']);
    const fields = new Set(['exe','dll','ini','card','disk','cmos','work','seconds','complete-crc','native-probe']);
    const result = {seconds:180};
    const seen = new Set();
    for (let index = 0; index < argv.length; index++) {
        const name = argv[index].slice(2);
        check(argv[index].startsWith('--') && (flags.has(name) || fields.has(name)) && !seen.has(name), `Unknown or repeated option: ${argv[index]}`);
        seen.add(name);
        result[name] = flags.has(name) ? true : argv[++index];
        check(result[name] != null, `Missing --${name} value`);
    }
    for (const field of ['exe','dll','ini','card','disk','cmos','work','native-probe']) check(result[field], `Missing --${field}`);
    result.seconds = Number(result.seconds);
    check(Number.isInteger(result.seconds) && result.seconds >= 1 && result.seconds <= 300, '--seconds must be 1..300');
    check(!result['launch-selected'] || result['complete-crc'], '--launch-selected requires --complete-crc');
    check(!result.lifecycle || (result.standard && result['complete-crc'] && !result['launch-selected']),
        '--lifecycle requires --standard and --complete-crc and excludes --launch-selected');
    check(!result['power-key'] || (result['complete-crc'] && !result['launch-selected']),
        '--power-key requires --complete-crc and excludes --launch-selected');
    return result;
}

class NativeProbe {
    constructor(supervisor, native, executable, framePath, seconds, sensitive) {
        this.lines = []; this.pending = []; this.buffer = ''; this.stderr = ''; this.error = null;
        this.process = spawn(supervisor, ['--tray=false', '--timeout', `${seconds + 90}s`, '--', native, executable, framePath,
            ...(sensitive ? ['--refresh-sensitive'] : [])],
            {windowsHide:true, stdio:['pipe','pipe','pipe']});
        this.process.stdout.setEncoding('utf8');
        this.process.stderr.setEncoding('utf8');
        this.process.stderr.on('data', text => { this.stderr = (this.stderr + text).slice(-65536); });
        this.process.stdout.on('data', text => {
            this.buffer += text;
            let end;
            while ((end = this.buffer.indexOf('\n')) !== -1) {
                const line = this.buffer.slice(0, end); this.buffer = this.buffer.slice(end + 1);
                try {
                    const value = JSON.parse(line);
                    if (this.pending.length) this.pending.shift().resolve(value);
                    else this.lines.push(value);
                } catch (error) { this.fail(error); this.process.kill(); }
            }
        });
        this.closed = new Promise(resolve => {
            this.process.on('error', error => { this.fail(error); resolve(-1); });
            this.process.on('close', code => {
                this.fail(new Error(`Native desktop probe ended (${code}): ${this.stderr}`));
                resolve(code);
            });
        });
        this.process.stdin.on('error', error => this.fail(error));
    }
    fail(error) {
        this.error = error;
        for (const waiter of this.pending.splice(0)) waiter.reject(error);
    }
    read() {
        if (this.lines.length) return Promise.resolve(this.lines.shift());
        if (this.error) return Promise.reject(this.error);
        return new Promise((resolve, reject) => this.pending.push({resolve, reject}));
    }
    async request(command) {
        if (this.error) throw this.error;
        this.process.stdin.write(command + '\n');
        return this.read();
    }
    async close() {
        if (!this.error) this.process.stdin.end('close\n');
        const code = await this.closed;
        check(code === 0, `Native desktop probe cleanup failed (${code}): ${this.stderr}`);
    }
}

async function observe(args, executable, native, supervisor) {
    const framePath = path.join(args.work, 'native-frame.bin');
    const client = new NativeProbe(supervisor, native, executable, framePath,
        args.seconds * (args.lifecycle ? 3 : 1), args.pc110);
    // The native probe compares full DIBs before reusing a transfer. JS still reads all pixels
    // and evaluates the guest checkpoint, counters and window identity.
    const encoded = new Map();
    const rows = [], result = {endpoint:'observation_limit', captures:0, unchanged_bytes:0, capture_ms:0, png_ms:0, hash_ms:0, encoded:0};
    const wait = async (predicate, label) => {
        const deadline = performance.now() + 10000;
        while (!await predicate()) {
            const status = await client.request('status');
            if (!status.alive || performance.now() >= deadline) {
                const screen = status.alive ? (await client.request('console')).text.trimEnd().slice(-400) : '';
                throw Error(label + ' failed or timed out ' + JSON.stringify(status) + ' ' + screen);
            }
            await sleep(50);
        }
    };
    // The Window title updates before the monitor accepts the next command.
    const command = async (name, message) => {
        const sent = performance.now();
        await client.request(name);
        await wait(async () => {
            const {text} = await client.request('console');
            const at = text.lastIndexOf(message);
            return at > text.lastIndexOf('> ' + name) &&
                (name !== 'resume' || at > text.lastIndexOf('Machine paused.')) &&
                text.includes('> ', at + message.length);
        }, message);
        result.command_ms[name] = Math.round(performance.now() - sent);
    };
    try {
        const ready = await client.read();
        check(!args['sample-rip'] || ready.pointer_bits === 64, 'Host-PC sampling requires an x64 native fixture');
        await wait(async () => (await client.request('console')).text.includes('> '), 'initial monitor');
        if (args.standard) {
            await client.request('speed standard');
            await wait(async () => (await client.request('console')).text.includes('Speed: standard'), 'standard speed');
            result.speed = 'standard';
        }
        const initial = await client.request('counters'), start = performance.now();
        if (args.pc110) {
            await client.request('info');
            await wait(async () => {
                const {text} = await client.request('console');
                return text.includes('498 ticks per poll, up to 3 ms deferred') &&
                    text.includes('Strict reload (no zero-descriptor substitution)') &&
                    text.includes('Host ISA + x87');
            }, 'PC110 service disclosure');
            result.enterFrames = [];
        }
        await client.request('start');
        await wait(() => client.request('window'), 'select Window');
        await wait(async () => (await client.request('status')).window !== '0', 'guest Window');
        let original = (await client.request('status')).window;
        let bootStart = start, fresh = true;
        result.command_ms = {};
        if (args.lifecycle) result.desktop_frames = [];
        let bytes, crc;
        let previousCrc = null, nextFrame = 0, launchTime = null, hostSamples = null;
        while ((performance.now() - bootStart) / 1000 < args.seconds) {
            if (args['sample-rip']) check((await client.request('status')).alive, 'Product exited during observation');
            const elapsed = (performance.now() - start) / 1000;
            if (args['sample-rip'] && elapsed >= 3) {
                const sample = await client.request('sample');
                hostSamples ??= {samples:[]};
                Object.assign(hostSamples, {thread_id:sample.thread_id, image_base:sample.image_base,
                    failures:sample.failures, suspended_seconds:sample.suspended_seconds});
                if (sample.sampled) hostSamples.samples.push([Math.round(elapsed * 1000), sample.offset]);
            }
            if (elapsed < nextFrame) { await sleep(10); continue; }
            nextFrame = elapsed + 0.3;
            const captureStart = performance.now();
            const frame = await client.request('capture');
            result.capture_ms += performance.now() - captureStart;
            check(frame.alive, 'Product exited during observation');
            check(frame.window === original, 'Guest Window unexpectedly replaced during capture');
            if (frame.frame) {
                if (!frame.unchanged) bytes = fs.readFileSync(framePath);
                else result.unchanged_bytes += bytes.length;
                ++result.captures;
                result.dib_allocations = frame.allocations;
                const {width, height} = frame;
                check(bytes.length === 8 + width * height * 4 && bytes.readUInt32LE() === width && bytes.readUInt32LE(4) === height, 'Invalid native capture data');
                const pixels = bytes.subarray(8), region = args.pc110 ? pixels : pixels.subarray(80 * width * 4, Math.min(height, 440) * width * 4);
                if (!frame.unchanged) crc = crc32(region).toString(16).padStart(8, '0');
                const identity = `${width}/${height}/${crc}`;
                if (identity !== previousCrc) {
                    const counters = await client.request('counters');
                    let nonuniform = false;
                    for (let index = 4; index < pixels.length; index += 4) if (pixels[index] !== pixels[0]) { nonuniform = true; break; }
                    const row = {wall_ms:Math.round(performance.now() - start), cpu_ms:counters.cpu_ms - initial.cpu_ms,
                        cycles:counters.cycles - initial.cycles, width, height, crc, title:frame.title, nonuniform};
                    // A retained desktop cannot satisfy a second boot checkpoint.
                    if (nonuniform && crc !== args['complete-crc']) fresh = true;
                    rows.push(row);
                    const file = path.join(args.work, `frame-${String(rows.length).padStart(4, '0')}.png`);
                    // OB300's checkpoint CRC excludes the margins. Compare the
                    // entire capture (including dimensions) before reuse.
                    const hashStart = performance.now();
                    const key = createHash('sha256').update(bytes).digest('hex');
                    result.hash_ms += performance.now() - hashStart;
                    if (encoded.has(key)) fs.copyFileSync(encoded.get(key), file);
                    else {
                        const encodeStart = performance.now();
                        fs.writeFileSync(file, png(width, height, pixels));
                        result.png_ms += performance.now() - encodeStart;
                        ++result.encoded;
                        encoded.set(key, file);
                    }
                    console.log(JSON.stringify(row));
                    if (args.pc110 && post102(previousCrc, identity)) {
                        result.endpoint = 'post_102';
                        break;
                    }
                    previousCrc = identity;
                }
                if (args.pc110 && args.fresh && crc === ['76f61bdb', 'fe711aac'][result.enterFrames.length]) {
                    result.enterFrames.push(crc);
                    await client.request('enter');
                }
                if (width === 640 && height === (args.pc110 ? 475 : 480) && crc === args['complete-crc'] && launchTime == null) {
                    if (args.lifecycle && fresh) {
                        result.desktop_frames.push(rows.length);
                        if (result.desktop_frames.length === 3) {
                            result.endpoint = 'requested_pixel_checkpoint';
                            break;
                        }
                        const reset = result.desktop_frames.length === 1;
                        const message = reset ? 'Machine reset and paused.' : 'Machine stopped.';
                        await command(reset ? 'reset' : 'stop', message);
                        console.log(message);
                        bootStart = performance.now();
                        fresh = false;
                        await client.request(reset ? 'resume' : 'start');
                        await wait(async () => {
                            const state = await client.request('status');
                            return state.window !== '0' && state.title.includes('(Running)');
                        }, 'running after ' + message);
                        original = (await client.request('status')).window;
                    } else if (!args.lifecycle && !args['launch-selected']) {
                        result.endpoint = 'requested_pixel_checkpoint';
                        break;
                    }
                    if (args.lifecycle) { await sleep(300); continue; }
                    const counters = await client.request('counters'); launchTime = performance.now();
                    result.launch = {wall_ms:Math.round(launchTime - start), cpu_ms:counters.cpu_ms - initial.cpu_ms,
                        cycles:counters.cycles - initial.cycles, input:'injected Window Enter make/break; not physical or RDP input'};
                    await client.request('enter');
                }
                if (launchTime != null && performance.now() - launchTime >= 30000) { result.endpoint = 'post_launch_observation_limit'; break; }
            }
            // Include capture and encoding time in the 300 ms sample period.
            const delay = args['sample-rip'] ? 10 : nextFrame * 1000 - (performance.now() - start);
            if (delay > 0) await sleep(delay);
        }
        if (hostSamples) result.host_samples = hostSamples;
        if (args['power-key'] && result.endpoint === 'requested_pixel_checkpoint') {
            await client.request('power-key');
            result.window_chord_sent = true;
            await sleep(4500);
        }
        await command('pause', 'Machine paused.');
        await wait(async () => (await client.request('status')).title.includes('(Paused)'), 'pause');
        await command('resume', 'Machine resumed.');
        await wait(async () => { const window = await client.request('status'); return window.window === original && window.title.includes('(Running)'); }, 'resume original Window');
        await client.request('exit');
        check((await client.request('wait-exit')).exit_code === 0, 'Product exit code is nonzero');
        check(rows.some(row => row.nonuniform), 'No nonuniform client image was captured');
        return {...result, pid:ready.pid, samples:rows, pause_resume_exit:true, initial_cpu_ms:initial.cpu_ms, initial_cycles:initial.cycles};
    } finally {
        await client.close();
        if (fs.existsSync(framePath)) fs.unlinkSync(framePath);
    }
}

// Both blink phases of the firmware error screen are required.
function post102(previous, current) {
    const a = '640/400/481bc974', b = '640/400/d92cec49';
    return (previous === a && current === b) || (previous === b && current === a);
}

async function run(args) {
    check(process.platform === 'win32', 'Private desktop observation requires Windows');
    args.work = path.resolve(args.work);
    const names = ['exe','dll','ini','card','disk','cmos'];
    const sources = Object.fromEntries(names.map(name => [name, fs.realpathSync(args[name])]));
    const native = fs.realpathSync(args['native-probe']);
    if (args['sample-rip']) {
        const image = fs.readFileSync(sources.exe);
        check(image.length >= 64 && image.readUInt32LE(60) + 6 <= image.length &&
            image.readUInt16LE(image.readUInt32LE(60) + 4) === 0x8664, '--sample-rip requires an AMD64 executable');
    }
    check(!fs.existsSync(args.work), '--work must not already exist');
    if (args.pc110) check(fs.statSync(sources.card).size === 4194304 &&
        fs.statSync(sources.disk).size === 4030464, 'Unexpected PC110 media sizes');
    else check(fs.statSync(sources.card).size === 16777216 && fs.statSync(sources.cmos).size === 128, 'System Card must be 16 MiB and CMOS seed 128 bytes');
    const lookup = spawnSync('cmake', ['-DHEADLESS_RUN_PRINT_PATH=ON', '-P', path.join(root, 'tools/shared/headless_run.cmake')],
        {encoding:'utf8', windowsHide:true, timeout:30000});
    check(lookup.status === 0, lookup.error?.message || lookup.stderr || 'Verified headless-run lookup failed');
    const stageStart = performance.now();
    const before = Object.fromEntries(names.map(name => [name, sha(sources[name])]));
    const hashed = performance.now();
    const ini = fs.readFileSync(sources.ini, 'utf8');
    const config = (args.pc110 ? ini : stagedIni(ini))
        .replace(/^backend\s*=.*$/m, 'backend=' + path.basename(sources.dll))
        .replaceAll('../../../../nxvm-assets', '../../nxvm-assets');
    const product = args.pc110 ? 'pc110' : 'ob300';
    fs.mkdirSync(path.dirname(args.work), {recursive:true});
    fs.mkdirSync(args.work);
    const app = path.join(args.work, 'product/assets');
    const media = path.join(args.work, 'nxvm-assets/media-nxvm', product);
    fs.mkdirSync(app, {recursive:true}); fs.mkdirSync(media, {recursive:true});
    const executable = path.join(app, path.basename(sources.exe));
    for (const [source, destination] of [[sources.exe, executable], [sources.dll, path.join(app, path.basename(sources.dll))], [sources.cmos, path.join(app, product + '.cmos')],
        [sources.card, path.join(media, args.pc110 ? 'pc110-personaware-slave.img' : 'system10-aba-common.bin')], [sources.disk, path.join(media, args.pc110 ? 'pc110-personaware-master-derived.img' : 'ob300-c.img')]]) {
        fs.copyFileSync(source, destination, fs.constants.COPYFILE_EXCL);
    }
    if (args.pc110 && !args.fresh)
        fs.copyFileSync(sources.cmos, path.join(app, 'pc110whp.cmos'), fs.constants.COPYFILE_EXCL);
    fs.writeFileSync(path.join(app, 'nxvm.ini'), config, {flag:'wx'});
    const result = {input_sha256:before, probe_sha256:sha(__filename), native_probe_sha256:sha(native), region:args.pc110 ? [0,0,640,475] : [0,80,640,440], poll_seconds:0.3};
    result.inputs_ms = hashed - stageStart;
    result.stage_ms = performance.now() - hashed;
    try { Object.assign(result, await observe(args, executable, native, lookup.stdout.trim())); }
    finally {
        const verifyStart = performance.now();
        if (args.pc110) result.isolated = sha(path.join(app, 'pc110.cmos')) === before.cmos &&
            !fs.readdirSync(app).some(file => file.includes('tft'));
        result.inputs_unchanged = names.every(name => sha(sources[name]) === before[name]);
        result.inputs_ms += performance.now() - verifyStart;
        fs.writeFileSync(path.join(args.work, 'result.json'), JSON.stringify(result, null, 2) + '\n');
    }
    check(result.inputs_unchanged, 'An original input changed during observation');
    const expected = args['launch-selected'] ? 'post_launch_observation_limit' : 'requested_pixel_checkpoint';
    check(!args['complete-crc'] || result.endpoint === expected, 'Requested pixel checkpoint was not reached: ' + result.endpoint);
    return result;
}

module.exports = {post102, png, stagedIni, options, run};
if (require.main === module) Promise.resolve().then(() => run(options(process.argv.slice(2))))
    .catch(error => { console.error(error.message); process.exitCode = 1; });
