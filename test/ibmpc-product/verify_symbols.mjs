import { checkNames, packageSources } from '../lib/support/verify_symbols.mjs';

checkNames(packageSources('ibmpc-product'), {
    allow: (file, name, kind) => kind === 'forward' &&
        file === 'src/ibmpc-product/command_interface.h' && name === 'emulator_session_command_provider'
});
