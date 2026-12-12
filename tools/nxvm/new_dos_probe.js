'use strict';
// The output is binary and must include NUL bytes; Node owns exact byte emission.
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const [directory, name, marker, exitText, ...extra] = process.argv.slice(2);
if (!directory || !name || !marker || extra.length || !/^[A-Za-z0-9][A-Za-z0-9._-]*$/.test(name) ||
    !/^(0|[1-9][0-9]*)$/.test(exitText || '') || Number(exitText) > 255 ||
    /[^\x00-\x7f]/.test(marker) || marker.includes('$')) {
    console.error('Usage: node new_dos_probe.js <directory> <name> <ASCII marker without $> <exit code 0..255>');
    process.exit(1);
}
const exitCode = Number(exitText);
const program = Buffer.concat([Buffer.from([0xba,0x0c,0x01,0xb4,0x09,0xcd,0x21,0xb8,exitCode,0x4c,0xcd,0x21]), Buffer.from(marker,'ascii'), Buffer.from([0x24])]);
const digest = crypto.createHash('sha256').update(program).digest('hex');
const lines = [
    '{',
    '    "format":  "ntvdm64-dos-probe-v1",',
    `    "name":  ${JSON.stringify(name)},`,
    '    "kind":  "com",',
    '    "origin":  "0x0100",',
    '    "interruptContract":  [',
    '                              "INT 21h AH=09h",',
    '                              "INT 21h AH=4Ch"',
    '                          ],',
    `    "marker":  ${JSON.stringify(marker)},`,
    `    "exitCode":  ${exitCode},`,
    `    "sha256":  "${digest}"`,
    '}'
];
fs.mkdirSync(directory, {recursive:true});
fs.writeFileSync(path.join(directory, `${name}.com`), program);
fs.writeFileSync(path.join(directory, `${name}.json`), '\ufeff' + lines.join('\r\n'), 'utf8');
