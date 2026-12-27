'use strict';

// Read one completed Windows qualification. Never start Ninja or CTest here.
const fs = require('node:fs');
const path = require('node:path');
const { hash } = require('./publication.js');
const read = f => JSON.parse(fs.readFileSync(f));
const relative = f => path.relative('.', f).replaceAll('\\', '/');

function compilations(build) {
    const links = {}, producers = {}, contracts = new Map();
    const graphs = new Map(), sources = new Map();
    for (const line of fs.readFileSync(path.join(build, 'build.log'), 'utf8').split(/\r?\n/)) {
        const link = line.match(/@([\w.-]+) Linking C (?:executable|static library|shared library) (.+)$/);
        if (link) {
            const key = link[1] + '/' + link[2];
            links[key] = (links[key] || 0) + 1;
        }
        if (!line.includes('Building C object ')) continue;
        const [, tree, object] = line.match(/@([\w.-]+) Building C object (.+)$/) || [];
        if (!tree) throw Error('Missing compile context: ' + line);
        const root = path.join('build/.ninja', tree);
        if (!graphs.has(tree)) {
            const file = path.join(root, 'compile_commands.json');
            const commands = read(file).map(c => [path.resolve(c.directory, c.output), c]);
            graphs.set(tree, new Map(commands));
        }
        const input = graphs.get(tree).get(path.resolve(root, object));
        if (!input) throw Error('Missing object mapping: ' + line);
        const source = relative(input.file);
        if (!sources.has(source)) sources.set(source, []);
        sources.get(source).push({ tree, object, command: input.command });
    }
    for (const [tree, commands] of graphs) {
        for (const [object, input] of commands) {
            const source = relative(input.file);
            const flags = input.command.replace(/ -o \S+ -c /, ' -c ');
            const key = JSON.stringify([tree, source, flags]);
            if (contracts.has(key)) throw Error('Duplicate producers: ' + contracts.get(key) + ', ' + object);
            contracts.set(key, object);
            (producers[source] ??= []).push({ tree, object: relative(object), flags });
        }
    }
    return { sources: Object.fromEntries(sources), links, producers };
}

function obligations(dir) {
    const tasks = read(path.join(dir, 'owners.json'));
    const results = new Map();
    for (const row of tasks) {
        const proof = read(path.join(dir, row.task + '.json'));
        if (proof.rc) throw Error('Failed batch: ' + row.task);
        for (const item of [...row.expected.map(name => ({ id: row.id, name })), ...row.covers]) {
            const key = item.id + '/' + item.name;
            if (results.has(key)) throw Error('Repeated obligation: ' + key);
            results.set(key, { owner: row.owner, task: row.task, execution: row.id });
        }
    }
    const tests = Object.create(null);
    for (const file of fs.readdirSync(dir).filter(f => f.endsWith('-list.log'))) {
        const id = file.slice(0, -9);
        const proof = read(path.join(dir, id + '-list.json'));
        const list = path.join(dir, file);
        if (hash(list) !== proof.sha256) throw Error('Changed inventory: ' + id);
        for (const { name } of read(list).tests) {
            const key = id + '/' + name;
            const result = results.get(key);
            results.delete(key);
            tests[name] ??= [];
            tests[name].push({ id, inventory: proof.reused ? 'cached' : 'fresh', ...result });
        }
    }
    if (results.size) throw Error('Missing registrations: ' + [...results.keys()]);
    return tests;
}

const temp = require('./temp.js');
const dir = temp.evidence(path.join(temp.root, process.argv[2]));
const state = read(path.join(dir, 'receipt.json')).state;
if (state.phase !== 'tested') throw Error('Expected completed test receipt');
const work = compilations(temp.evidence(state.build));
const tests = obligations(dir);
console.log(JSON.stringify({ ...work, tests }, null, 2));
