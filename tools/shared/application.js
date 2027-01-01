'use strict';

// The product registrations are the ownership authority. Profile fixtures
// carry the shared Board label but run against the selected product.

const { component } = require('./layers.js');
const { policies, products, assigned } = require('./registrations');
function owns(app, arch, name, labels) {
    const policy = policies[app];
    if (policy?.accepts) return policy.accepts(name);
    if (assigned.has(name)) return assigned.get(name) === app;
    if (labels.includes('unit')) return labels.includes(app) || labels.includes(component(app));
    if (!labels.includes('integration')) return false;
    if (policy?.profileTests)
        return arch === 'x64' && (name.startsWith('integration.') || name === app + '.integration/setup');
    return labels.includes(app) || labels.includes(component(app)) ||
        !!policy?.defaultTests && (name.startsWith('integration.') || labels.includes(app + '-whp'));
}

function graphsForApp(rows, app) {
    const trees = new Map();
    for (const { id, tree, arch } of rows) {
        const required = ['unit'];
        if (arch === 'x64' || products[app]?.variants.includes('32'))
            required.push('integration');
        trees.set(id, { tree, required, applies: (name, properties) =>
            owns(app, arch, name, properties.find(p => p.name === 'LABELS').value) });
    }
    return trees;
}

module.exports = { owns, graphsForApp };
