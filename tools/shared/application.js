'use strict';

// The product registrations are the ownership authority. Profile fixtures
// carry the shared Board label but run against the selected product.

const { component } = require('./layers.js');
function owns(app, arch, name, labels) {
    if (app === 'runos') return name.startsWith('runos.') || name === 'x86-core-whp.links/dll-runos' || name === 'x86-core-soft.links/dll-runos-test-soft-check';
    if (name === 'repository.myob300-desktop-data') return app === 'myob300';
    if (labels.includes('unit')) return labels.includes(app) || labels.includes(component(app));
    if (!labels.includes('integration')) return false;
    if (['my5160', 'my5170'].includes(app))
        return arch === 'x64' && (name.startsWith('integration.') || name === app + '.integration/setup');
    if (app === 'nxvm' && name.startsWith('integration.'))
        return name !== 'ibmpc-machine.integration/backend_contract_whp';
    return labels.includes(app) || labels.includes(component(app)) ||
        (app === 'nxvm' && labels.includes('nxvm-whp'));
}

function graphsForApp(rows, app) {
    const trees = new Map();
    for (const { id, tree, arch } of rows) {
        const required = ['unit'];
        if (arch === 'x64' || ['mynes', 'myraidenii', 'mypc110', 'nxvm'].includes(app))
            required.push('integration');
        trees.set(id, { tree, required, applies: (name, properties) =>
            owns(app, arch, name, properties.find(p => p.name === 'LABELS').value) });
    }
    return trees;
}

module.exports = { owns, graphsForApp };
