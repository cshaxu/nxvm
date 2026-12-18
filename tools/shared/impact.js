'use strict';

// The accepted base is supplied by the task, never inferred from HEAD~1.
// Use --no-renames so moves across an ownership boundary expand the scope.
const { git, head } = require('./handoff.js');
const { hash } = require('./publication.js');
const fs = require('node:fs');
const split = value => value.split('\0').filter(Boolean);

function impact(base, delivery) {
    const all = split(git('ls-files', '-z')).filter(f => /^assets\/[^/]+\/[^/]+\.exe$/.test(f));
    const baseline = base || head();
    if (!/^[a-f0-9]{40}$/.test(baseline)) throw new Error('Expected full accepted base ID');
    git('merge-base', '--is-ancestor', baseline, 'HEAD');
    const changed = [...new Set([
        ...split(git('diff', '--no-renames', '--name-only', '-z', baseline)),
        ...split(git('diff', '--no-renames', '--name-only', '--cached', '-z', baseline)),
        ...split(git('ls-files', '--others', '--exclude-standard', '-z'))
    ])].sort();
    const privateInput = /^(?:(?:src|test)\/app-runos|(?:cmake|tools)\/runos)\//;
    const local = changed.some(f => privateInput.test(f)) &&
        changed.every(f => privateInput.test(f) || /^(docs|assets)\/runos\//.test(f));
    const product = delivery && local ? 'runos' : 'all';
    if (product === 'runos') {
        const frozen = JSON.parse(fs.readFileSync('tools/nxvm/shared_baseline.json'));
        if (!Object.keys(frozen.trees).length) throw new Error('Empty freeze');
        for (const [dir, tree] of Object.entries(frozen.trees))
            if (git('rev-parse', 'HEAD:' + dir) !== tree) throw new Error('Changed frozen tree: ' + dir);
    }
    const outputs = all.filter(f => product === 'all' || f === 'assets/runos/runos.exe');
    const excluded = all.filter(f => !outputs.includes(f));
    const preserved = Object.fromEntries(excluded.map(f => [f, fs.existsSync(f) ? hash(f) : null]));
    return { baseline, changed, product, outputs, preserved };
}

function protect(state) {
    for (const [file, before] of Object.entries(state.preserved))
        if ((fs.existsSync(file) ? hash(file) : null) !== before)
            throw new Error('Unrelated release changed: ' + file);
}

module.exports = { impact, protect };
