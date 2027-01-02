export const nativeHeader = /(?:^|\/)(windows|winnt|winuser|winbase|wincon|wingdi|winmm|mmsystem|winsock2?|processthreadsapi|synchapi|io|direct|process|conio|pthread|unistd|sys\/[^/]+|os_\w+_interface)\.h$/i;
const nativeUse = /\b(?:_?WIN(?:32|64)(?:_WINNT)?|__linux__|__unix__|__APPLE__|__MINGW(?:32|64)__|dlopen|dlsym|dlclose|LoadLibrary(?:Ex)?[AW]|GetProcAddress|lib_(?:win32|linux)_\w+|_w(?:remove|fopen)|GetTickCount(?:64)?|GetProcessTimes|GetCurrentProcess(?:Id)?|GetConsole(?:Mode|Window|ProcessList)|ReadConsole[AW]|GetStdHandle|GetStartupInfo[AW]|SystemParametersInfo[AW]|AdjustWindowRect(?:Ex)?|Sleep|WaitFor(?:Single|Multiple)Objects?|SetEvent|ResetEvent|CloseHandle|Create(?:Thread|Event|Process)[AW]?|Interlocked\w+|pthread_\w+)\b/;
const nativeDisplay = /\b(?:(?:LP|P)?(?:BITMAP(?:INFO(?:HEADER)?)?|RGBQUAD|SMALL_RECT|PALETTEENTRY|CONSOLE_GRAPHICS_BUFFER_INFO)|HANDLE|InvalidateConsoleDIBits)\b/;

export function nativeOperation(code) {
    return code.match(nativeUse) || code.match(nativeDisplay);
}

export function checkPackageHeader(file, header, outward) {
    const parts = header.replaceAll('\\', '/').toLowerCase().split('/');
    for (const target of outward)
        if (parts.includes(target))
            throw Error('Outward component path reference: ' + file + ' -> ' + header);
}

export function checkPortable(file, text, code, outward = []) {
    const portable = !/\/(win32|linux)\//.test(file);
    const operation = portable && nativeOperation(code);
    if (operation) throw Error(file + ': native operation ' + operation[0]);
    for (const [, header] of text.matchAll(/^[ \t]*#[ \t]*include\s*[<"]([^>"\n]+)[>"]/gm)) {
        checkPackageHeader(file, header, outward);
        if (portable && nativeHeader.test(header)) throw Error(file + ': native header ' + header);
    }
}
