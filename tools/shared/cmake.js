'use strict';

// Use the caller's directory or the normal executable search path.
const bin = process.env.NXVM_CMAKE_BIN || '';
const tool = name => require('node:path').join(bin, name + '.exe');
module.exports = { cmake: tool('cmake'), ctest: tool('ctest') };
