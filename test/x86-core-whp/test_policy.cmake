set(x86-core-whp_test_disk_write NONE)
set(test_layers lib x86-core-base x86-core-whp)
set(test_forbidden_targets x86-core-machine)
set(test_headers_population_smoke.c [["x86-core-whp/population.h"]])
set(test_headers_store_smoke.c "<winerror.h>" [["x86-core-whp/scalar.h"]])
set(test_vocabulary x86_core_whp_test_vocabulary)

function(x86_core_whp_test_vocabulary relative source)
    # Only the register probe implements these native WHv imports.
    if(relative STREQUAL "store_smoke.c")
        string(REGEX REPLACE [[HRESULT WINAPI __wrap_WHv(GetVirtualProcessorRegisters|SetVirtualProcessorRegisters|TranslateGva)]]
            "lib_status whp_import" source "${source}")
        string(REGEX REPLACE [[UINT32 (vp|count)]] "lib_u32 value" source "${source}")
    endif()
    lib_c_tokens(tokens "${source}")
    lib_check_shared_vocabulary("${relative}" "${source}" TEST "${tokens}")
endfunction()
