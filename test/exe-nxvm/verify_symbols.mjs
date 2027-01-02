import { checkNames, packageSources } from '../lib/support/verify_symbols.mjs';

function exeNxvmAbi(file, name, kind) {
    if (kind === 'forward' && file === 'src/exe-nxvm/nxvm_backend_interface.h')
        return /^(emulator_machine|emulator_product_machine|emulator_session_command_provider|kvm_base_hotkey_registry)$/.test(name);
    if (file === 'src/exe-nxvm/nxvm_backend_interface.h')
        return /^(NXVM_BACKEND_(INTERFACE_H|ABI|DEFINE)|nxvm_backend_(pair|definition|product|request|descriptor|query_fn|query))$/.test(name);
    if (file === 'src/exe-nxvm/nxvm_storage_interface.h') return name === 'NXVM_STORAGE_INTERFACE_H';
    if (file === 'src/exe-nxvm/main.c') return kind === 'function' && name === 'main';
    return file === 'test/exe-nxvm/config.c' && kind === 'function' && /^__wrap_f(printf|write)$/.test(name);
}

const files = packageSources('exe-nxvm');
checkNames(files, { allow: exeNxvmAbi });
for (const [file, { text }] of files) {
    for (const match of text.matchAll(/^\s*#\s*include\s*[<"]([^>"\n]+)[>"]/gm)) {
        const header = match[1];
        if (file === 'test/exe-nxvm/config.c' && /^\.\.\/lib\/(base\/path_probe|storage\/document)_interface\.h$/.test(header)) continue;
        if (file === 'test/exe-nxvm/presentation.c' && header === 'exe-nxvm/product.c') continue;
        if (/^exe-nxvm\/[a-z_]+\.h$/.test(header) && files.has('src/' + header)) continue;
        if (/^(lib\/(types|base|ini|storage|console|window)|emulator\/(product|session))\/[a-z0-9_]+_interface\.h$/.test(header) &&
            !(file.startsWith('src/') && header === 'lib/types/test_interface.h')) continue;
        throw Error('Host include: ' + file + ' -> ' + header);
    }
}
