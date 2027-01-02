import { checkNames, packageSources } from '../lib/support/verify_symbols.mjs';

checkNames(packageSources('x86-debug'), {
    legacy: /^src\/x86-debug\//
});
