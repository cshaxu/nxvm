/* Build-time conversion of fixed RunOS HLSL entry points to C data. */
#include <windows.h>
#include <d3dcompiler.h>
#include <stdio.h>

static int emit(FILE *out, const char *name, ID3DBlob *code)
{
    const BYTE *data = code->lpVtbl->GetBufferPointer(code);
    const SIZE_T size = code->lpVtbl->GetBufferSize(code);
    fprintf(out, "static const BYTE app_runos_machine_%s[] = {", name);
    for (SIZE_T i = 0; i < size; ++i)
        fprintf(out, "%s%u,", i % 24 ? "" : "\n    ", (unsigned)data[i]);
    fputs("\n};\n", out);
    return ferror(out);
}

static int compile(FILE *out, const WCHAR *source, const char *entry, const char *name)
{
    ID3DBlob *code = NULL, *errors = NULL;
    const char *profile = entry[0] == 'v' ? "vs_4_0" : "ps_4_0";
    HRESULT hr = D3DCompileFromFile(source, NULL, NULL, entry, profile,
        D3DCOMPILE_WARNINGS_ARE_ERRORS, 0, &code, &errors);
    if (errors) {
        fputs(errors->lpVtbl->GetBufferPointer(errors), stderr);
        errors->lpVtbl->Release(errors);
    }
    if (FAILED(hr)) {
        fprintf(stderr, "%ls %s: %08lx\n", source, entry, (unsigned long)hr);
        return 1;
    }
    int failed = emit(out, name, code);
    code->lpVtbl->Release(code);
    return failed;
}

int wmain(int argc, wchar_t **argv)
{
    static const struct { const wchar_t *source; const char *entry, *name; } programs[] = {
        {L"strip.hlsl", "vs", "strip_vs"},
        {L"strip.hlsl", "ps", "strip_ps"},
        {L"strip.hlsl", "psImage", "image_ps"},
        {L"strip.hlsl", "psFilter", "filter_ps"},
        {L"strip.hlsl", "psDepth", "depth_ps"},
        {L"stretch.hlsl", "vs", "stretch_vs"},
        {L"stretch.hlsl", "ps", "stretch_ps"},
        {L"stretch.hlsl", "psLinear", "linear_ps"}
    };
    if (argc != 2) return 1;
    FILE *out = _wfopen(argv[1], L"wb");
    if (!out) return 1;
    int failed = 0;
    for (SIZE_T i = 0; i < ARRAYSIZE(programs); ++i) {
        failed = compile(out, programs[i].source, programs[i].entry, programs[i].name);
        if (failed) break;
    }
    if (fclose(out)) failed = 1;
    if (failed) _wremove(argv[1]);
    return failed;
}
