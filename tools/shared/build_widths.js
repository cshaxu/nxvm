'use strict';

// The supervisor owns this process and both compiler process trees. Only
// complete, unfiltered qualification uses two independent architecture lanes.
const fs = require('node:fs');
const path = require('node:path');
const { spawn } = require('node:child_process');
const [cmake, output, ...args] = process.argv.slice(2);
const widths = ['x64', 'x86'];
const slots = Number(process.env.NXVM_JOBS || 8);

function build(width, index) {
    const dir = path.join(output, width);
    fs.mkdirSync(dir);
    const jobs = Math.floor((slots + 1 - index) / 2);
    const started = performance.now();
    return new Promise((resolve, reject) => {
        const child = spawn(cmake, ['-DWIDTH=' + width, '-DRECEIPT=' + dir.replaceAll('\\', '/'), ...args],
            { env: { ...process.env, NXVM_JOBS: String(jobs) }, stdio: 'inherit', windowsHide: true });
        child.once('error', reject);
        child.once('close', code => {
            console.log(width, jobs, 'slots', Math.round(performance.now() - started), 'ms');
            if (code === 0) resolve(dir);
            else reject(Error(width + ' build exited ' + code));
        });
    });
}

async function assemble() {
    const results = await Promise.allSettled(widths.map(build));
    for (const result of results) if (result.status === 'rejected') throw result.reason;
    for (const { value: dir } of results) {
        for (const name of fs.readdirSync(dir)) {
            const file = path.join(dir, name);
            const target = path.join(output, name);
            if (name.endsWith('.txt')) fs.appendFileSync(target, fs.readFileSync(file));
            else if (name.endsWith('.exe')) fs.renameSync(file, target);
        }
    }
}

assemble().catch(error => { console.error(error); process.exitCode = 1; });
