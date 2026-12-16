'use strict';

// In-memory fixtures exercise rejection paths without changing a package.
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const verify = require('./verification_preflight.js');
const header = '# sha256-manifest-v1\n';
const body = Buffer.from('fixture\n');
const hash = createHash('sha256').update(body).digest('hex').toUpperCase();
const line = name => hash + '  ' + name + '\n';
const manifest = 'MANIFEST.sha256';

function check(lines, names = ['a'], content = body, prefix = header) {
    const seen = new Set();
    return verify([manifest, ...names], name => {
        assert.ok(name === manifest || names.includes(name));
        assert.ok(!seen.has(name), 'repeated read: ' + name);
        seen.add(name);
        return name === manifest ? Buffer.from(prefix + lines) : content;
    });
}

const good = check(line('a') + line('b'), ['b', 'a']);
assert.equal(good.members, 2);
assert.equal(good.bytes, 2 * body.length);
assert.throws(() => verify([], assert.fail), /missing manifest/);
assert.throws(() => check('', [], body, 'bad\n'), /invalid manifest header/);
assert.throws(() => check(line('a') + header), /invalid manifest line/);
assert.throws(() => check(line('a').slice(1)), /invalid manifest line/);
assert.throws(() => check(line('a') + line('a')), /duplicate manifest path/);
assert.throws(() => check(line('b') + line('a'), ['a', 'b']), /unordered manifest path/);
assert.throws(() => check(line('../outside')), /missing source/);
assert.throws(() => check(line('a'), ['a', 'b']), /manifest missing path/);
assert.throws(() => check(line('a'), ['a'], Buffer.from('changed')), /manifest mismatch/);
assert.throws(() => check(line('a'), ['a'], Buffer.from('fixture\r\n')), /source must use LF/);
assert.throws(() => check(line('a') + '\r'), /manifest must use LF/);
console.log('Preflight membership, one-read and rejection controls passed');
