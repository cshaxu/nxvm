'use strict';

const assert = require('node:assert/strict');
const { merge } = require('../../tools/nxvm/verify_standalone.js');
const names = ['one', 'two', 'three', 'four'];
const row = id => id + ': Test command: test.exe\n' + id +
    ': Working Directory: work\nLabels: unit\n  Test #' + id + ': ' + names[id - 1];
const plan = ids => ids.map(row).join('\n\n') + '\n\nTotal Tests: ' + ids.length + '\n';
const part = ids => 'Added 0 tests to meet fixture requirements\n\n' + plan(ids);
const parts = [part([1, 4]), part([2]), part([3])];
assert.equal(merge(parts, names), plan([1, 2, 3, 4]));
assert.equal(merge([part([1, 2, 3, 4])], names), plan([1, 2, 3, 4]));
for (const broken of [part([1]), part([4, 1]), part([1, 1]), part([1, 2]),
    parts[0].replace('test.exe', ''), parts[0].replace('1: Working', '2: Working'),
    parts[0].replace('Added 0', 'Added 1'), parts[0].replace('Total Tests: 2', 'Total Tests: 1')])
    assert.throws(() => merge([broken, ...parts.slice(1)], names));
