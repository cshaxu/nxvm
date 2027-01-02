import { checkNames, packageSources } from './support/verify_symbols.mjs';

const files = packageSources('lib');
for (const path of ['console_interface.h', 'console.c']) {
    if (/\b(?:lib_)?console_broker_cooked(?:_|\b)/.test(files.get('src/lib/console-broker/' + path).code))
        throw Error('Console broker retains monitor-specific ownership');
}
checkNames(files, { legacy: /^src\/lib\/types\// });
