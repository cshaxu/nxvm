'use strict';

// Direct Node entry points use the same version selection as the CMD launchers.
const { execFileSync } = require('node:child_process');
const path = require('node:path');
const bin = execFileSync('cmd.exe', ['/d', '/c', 'call cmake.cmd --print'], {
    cwd: __dirname, windowsHide: true, encoding: 'utf8', timeout: 30000
}).trim().split(/\r?\n/).find(line => /^NXVM_CMAKE_BIN=/i.test(line))?.slice('NXVM_CMAKE_BIN='.length) || '';
if (!path.isAbsolute(bin)) throw new Error('Expected CMake and CTest 4.4.1');
process.env.Path = bin + path.delimiter + process.env.Path;
module.exports = { cmake: path.join(bin, 'cmake.exe'), ctest: path.join(bin, 'ctest.exe') };
