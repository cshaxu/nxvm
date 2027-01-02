import { checkNames, packageSources } from './support/verify_symbols.mjs';

const files = packageSources('lib');
for (const path of ['console_interface.h', 'console.c']) {
    if (/\b(?:lib_)?console_broker_cooked(?:_|\b)/.test(files.get('src/lib/console-broker/' + path).code))
        throw Error('Console broker retains monitor-specific ownership');
}
// These observers enter the real lock or binding call after synchronizing the test.
function observes(file, name, hook) {
    if (file === 'test/lib/console-broker/console_broker_smoke.c')
        return (name === 'lib_console_set_output_binding' && hook === 'lib_console_broker_test_tracked_output_binding') ||
            (/^lib_base_sync_mutex_(un)?lock$/.test(name) && hook === name.replace('lib_base_sync_mutex_', 'lib_console_broker_test_tracked_'));
    if (file === 'test/lib/console/win32/output_gate.c')
        return name === 'lib_base_sync_mutex_lock' && hook === 'lib_console_win32_test_enter_gate';
    return /^test\/lib\/console(-broker)?\//.test(file) &&
        /^lib_base_sync_mutex_(create|destroy|lock)$/.test(name) &&
        hook === name.replace('lib_base_sync_mutex_', 'lib_fixtures_test_tracked_').replace('_lock', '_enter');
}
checkNames(files, { legacy: /^src\/lib\/types\//, observes });
