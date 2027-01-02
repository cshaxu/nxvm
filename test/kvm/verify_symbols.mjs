import { checkNames, packageSources } from '../lib/support/verify_symbols.mjs';

checkNames(packageSources('kvm'), {
    allow: (file, name, kind) => kind === 'forward' &&
        file === 'src/kvm/session/session_interface.h' && name === 'kvm_base_publisher'
});
